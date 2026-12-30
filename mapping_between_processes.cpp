#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <semaphore.h>
#include <unistd.h>
#include <cerrno>
#endif

#include <cstring>
#include <array>
#include <string_view>
#include <iostream>

#ifdef _WIN32
const wchar_t* shmName = L"Local\\MySharedMemory";
const wchar_t* dataWrittenEventName = L"Local\\DataWrittenEvent";
const wchar_t* dataReadEventName = L"Local\\DataReadEvent";
#else
constexpr auto shmName = "/cpp_practice_memory";
constexpr auto dataWrittenEventName = "/cpp_practice_written";
constexpr auto dataReadEventName = "/cpp_practice_read";
#endif
const int BUF_SIZE = 512;

class SharedMemoryManager {
public:
    SharedMemoryManager() = default;
    SharedMemoryManager(const SharedMemoryManager&) = delete;
    SharedMemoryManager& operator=(const SharedMemoryManager&) = delete;

    bool open() {
#ifdef _WIN32
        hMapFile = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, BUF_SIZE, shmName);
        if (!hMapFile) return false;
        isWriter = GetLastError() != ERROR_ALREADY_EXISTS;
        pBuf = static_cast<char*>(MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, BUF_SIZE));
        hDataWritten = CreateEventW(nullptr, FALSE, FALSE, dataWrittenEventName);
        hDataRead = CreateEventW(nullptr, FALSE, FALSE, dataReadEventName);
        return pBuf && hDataWritten && hDataRead;
#else
        shmFd = shm_open(shmName, O_CREAT | O_EXCL | O_RDWR, 0600);
        isWriter = shmFd != -1;
        if (isWriter) {
            if (ftruncate(shmFd, BUF_SIZE) == -1) return false;
        } else {
            if (errno != EEXIST) return false;
            shmFd = shm_open(shmName, O_RDWR, 0600);
            if (shmFd == -1) return false;
            struct stat info{};
            if (fstat(shmFd, &info) != 0 || info.st_uid != geteuid() || info.st_size != BUF_SIZE)
                return false;
        }
        void* mapping = mmap(nullptr, BUF_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shmFd, 0);
        if (mapping == MAP_FAILED) return false;
        pBuf = static_cast<char*>(mapping);
        hDataWritten = sem_open(dataWrittenEventName, O_CREAT, 0600, 0);
        hDataRead = sem_open(dataReadEventName, O_CREAT, 0600, 0);
        return hDataWritten != SEM_FAILED && hDataRead != SEM_FAILED;
#endif
    }

    bool writer() const { return isWriter; }

    ~SharedMemoryManager() {
#ifdef _WIN32
        if (pBuf) UnmapViewOfFile(pBuf);
        if (hMapFile) CloseHandle(hMapFile);
        if (hDataWritten) CloseHandle(hDataWritten);
        if (hDataRead) CloseHandle(hDataRead);
#else
        if (pBuf) munmap(pBuf, BUF_SIZE);
        if (shmFd != -1) close(shmFd);
        if (hDataWritten != SEM_FAILED) sem_close(hDataWritten);
        if (hDataRead != SEM_FAILED) sem_close(hDataRead);
        if (isWriter) {
            shm_unlink(shmName);
            sem_unlink(dataWrittenEventName);
            sem_unlink(dataReadEventName);
        }
#endif
    }

    bool Write(std::string_view message) {
        if (!isWriter || message.size() >= BUF_SIZE) return false;
        std::memcpy(pBuf, message.data(), message.size());
        pBuf[message.size()] = '\0';
#ifdef _WIN32
        return SetEvent(hDataWritten) && wait_for_peer(hDataRead);
#else
        return sem_post(hDataWritten) == 0 && wait_for_peer(hDataRead);
#endif
    }

    bool Read() {
        if (isWriter || !wait_for_peer(hDataWritten)) return false;
        std::array<char, BUF_SIZE> message{};
        std::memcpy(message.data(), pBuf, message.size());
        std::memset(pBuf, 0, BUF_SIZE);
#ifdef _WIN32
        if (!SetEvent(hDataRead)) return false;
#else
        if (sem_post(hDataRead) != 0) return false;
#endif
        if (!std::memchr(message.data(), '\0', message.size())) return false;
        std::cout << "Received data: " << message.data() << std::endl;
        return true;
    }

private:
    static constexpr int timeout_seconds = 60;
#ifdef _WIN32
    static bool wait_for_peer(HANDLE event) {
        return WaitForSingleObject(event, timeout_seconds * 1000) == WAIT_OBJECT_0;
    }
#else
    static bool wait_for_peer(sem_t* event) {
        timespec deadline{};
        if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) return false;
        deadline.tv_sec += timeout_seconds;
        while (sem_timedwait(event, &deadline) != 0) {
            if (errno != EINTR) return false;
        }
        return true;
    }
#endif
    bool isWriter = false;
#ifdef _WIN32
    HANDLE hMapFile = nullptr, hDataWritten = nullptr, hDataRead = nullptr;
#else
    int shmFd = -1;
    sem_t* hDataWritten = SEM_FAILED;
    sem_t* hDataRead = SEM_FAILED;
#endif
    char* pBuf = nullptr;
};

int main() {
    SharedMemoryManager shmManager;
    if (!shmManager.open()) {
        std::cerr << "Failed to initialise shared memory.\n";
        return 1;
    }
    const bool isFirstProcess = shmManager.writer();
    if (isFirstProcess) {
        std::cout << "Waiting for a second process..." << std::endl;
    }
    const bool success = isFirstProcess ? shmManager.Write("Hello from shared memory!") : shmManager.Read();
    if (!success) {
        std::cerr << "Shared memory exchange failed or timed out.\n";
        return 1;
    }

    std::cout << (isFirstProcess ? "First process: exit" : "Second process: exit") << std::endl;
    return 0;
}
