#include <thread>
#include <string_view>
#include <memory>
#include <stdexcept>
#include <string>
#include <curl/curl.h>
#include <future>
#include <list>
#include <chrono>
#include <cstdio>

// declarations for download_image helper function
size_t download_image(int image_num);
size_t write_callback(char*, size_t size, size_t nmemb, void*);

// sequential implementation of image downloader
size_t sequential_image_downloader(int num_images) {
    size_t total_bytes = 0;
    for (int i = 1; i <= num_images; i++) {
        total_bytes += download_image(i);
    }
    return total_bytes;
}

// parallel implementation of image downloader
size_t parallel_image_downloader(int num_images) {
    size_t total_bytes = 0;
    std::list<std::future<size_t>> download_futures;
    for (int i = 1; i <= num_images; i++) {
        download_futures.push_back(std::async(std::launch::async, download_image, i));
    }
    for (int i = 1; i <= num_images; i++) {
        total_bytes += download_futures.front().get();
        download_futures.pop_front();
    }
    return total_bytes;
}

// Set once before launching any workers.
std::string base_url;

bool valid_base(const std::string& base, bool small_run) {
    std::string_view url(base);
    if (url.find_first_of("?#\\ \r\n\t") != url.npos) return false;
    if (!url.starts_with("https://")) {
        // Only the small loopback benchmark may use plaintext HTTP.
        constexpr std::string_view prefix = "http://127.0.0.1:";
        if (!small_run || !url.starts_with(prefix)) return false;
        auto port = url.substr(prefix.size());
        port = port.substr(0, port.find('/'));
        if (port.empty() || port.find_first_not_of("0123456789") != port.npos) return false;
    }
    std::unique_ptr<CURLU, decltype(&curl_url_cleanup)> parsed(curl_url(), curl_url_cleanup);
    return parsed && curl_url_set(parsed.get(), CURLUPART_URL, base.c_str(),
                                  CURLU_DISALLOW_USER) == CURLUE_OK;
}

void check_curl(CURLcode result) {
    if (result != CURLE_OK) throw std::runtime_error(curl_easy_strerror(result));
}

size_t download_image(int image_num) {
    char suffix[32];
    snprintf(suffix, sizeof(suffix), "/image%03d.jpg", image_num);
    const auto url = base_url + suffix;
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), curl_easy_cleanup);
    if (!curl) throw std::runtime_error("curl_easy_init failed");

    const bool local = base_url.starts_with("http://");
    check_curl(curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str()));
    check_curl(curl_easy_setopt(curl.get(), CURLOPT_PROTOCOLS_STR, local ? "http" : "https"));
    if (local) check_curl(curl_easy_setopt(curl.get(), CURLOPT_NOPROXY, "*"));
    check_curl(curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_callback));
    check_curl(curl_easy_setopt(curl.get(), CURLOPT_FAILONERROR, 1L));
    check_curl(curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, 10L));
    check_curl(curl_easy_setopt(curl.get(), CURLOPT_NOSIGNAL, 1L));
    check_curl(curl_easy_perform(curl.get()));

    long status = 0;
    check_curl(curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &status));
    if (status != 200) throw std::runtime_error("Expected HTTP 200");
    curl_off_t bytes = 0;
    check_curl(curl_easy_getinfo(curl.get(), CURLINFO_SIZE_DOWNLOAD_T, &bytes));
    return static_cast<size_t>(bytes);
}

// support function for the download_image helper function
size_t write_callback(char*, size_t size, size_t nmemb, void*) {
    return size * nmemb;
}

int benchmark(bool small_run) {
    const int NUM_EVAL_RUNS = small_run ? 1 : 3;
    const int NUM_IMAGES = small_run ? 3 : 50;

    printf("Evaluating Sequential Implementation...\n");
    std::chrono::duration<double> sequential_time(0);
    size_t sequential_result = sequential_image_downloader(NUM_IMAGES); // "warm up"
    for (int i = 0; i < NUM_EVAL_RUNS; i++) {
        auto startTime = std::chrono::high_resolution_clock::now();
        sequential_result = sequential_image_downloader(NUM_IMAGES);
        sequential_time += std::chrono::high_resolution_clock::now() - startTime;
    }
    sequential_time /= NUM_EVAL_RUNS;

    printf("Evaluating Parallel Implementation...\n");
    std::chrono::duration<double> parallel_time(0);
    size_t parallel_result = parallel_image_downloader(NUM_IMAGES); // "warm up"
    for (int i = 0; i < NUM_EVAL_RUNS; i++) {
        auto startTime = std::chrono::high_resolution_clock::now();
        parallel_result = parallel_image_downloader(NUM_IMAGES);
        parallel_time += std::chrono::high_resolution_clock::now() - startTime;
    }
    parallel_time /= NUM_EVAL_RUNS;

    // display sequential and parallel results for comparison
    if (sequential_result != parallel_result) {
        printf("ERROR: Result mismatch!\n  Sequential Result = %zu\n  Parallel Result = %zu\n", sequential_result, parallel_result);
        return 1;
    }
    printf("Downloaded %zu bytes per run.\n", parallel_result);
    printf("Average Sequential Time: %.2f ms\n", sequential_time.count() * 1000);
    printf("  Average Parallel Time: %.2f ms\n", parallel_time.count() * 1000);
    printf("Speedup: %.2f\n", sequential_time / parallel_time);
    printf("Efficiency %.2f%%\n", 100 * (sequential_time / parallel_time) / std::thread::hardware_concurrency());
    return 0;
}

int main(int argc, char** argv) {
    if (argc != 3 || (std::string_view(argv[1]) != "--small" && std::string_view(argv[1]) != "--full")) {
        std::fprintf(stderr, "Usage: download_images --small|--full https://host/path\n");
        return 2;
    }
    const bool small_run = std::string_view(argv[1]) == "--small";
    base_url = argv[2];
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) return 1;
    if (!valid_base(base_url, small_run)) {
        std::fprintf(stderr, "Invalid base URL. Use HTTPS without credentials, query or fragment.\n");
        curl_global_cleanup();
        return 2;
    }
    int status = 1;
    try {
        status = benchmark(small_run);
    } catch (const std::exception& error) {
        fprintf(stderr, "Download failed: %s\n", error.what());
    }
    curl_global_cleanup();
    return status;
}
