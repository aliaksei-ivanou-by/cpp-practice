/**
 * Chopping vegetables with a thread pool
 */
#include <thread>
#include <iostream>
#include <syncstream>
#include <boost/asio/post.hpp>
#include <boost/asio/thread_pool.hpp>

void vegetable_chopper(int vegetable_id) {
    std::osyncstream(std::cout) << "Thread " << std::this_thread::get_id()
                               << " chopped vegetable " << vegetable_id << ".\n";
}

int main() {
    boost::asio::thread_pool pool(4); // 4 threads
    for (int i = 0; i < 100; i++) {
        boost::asio::post(pool, [i]() {vegetable_chopper(i); });
    }
    pool.join();
}