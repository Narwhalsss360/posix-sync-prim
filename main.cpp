#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <print>
#include <pthread.h>
#include <thread>
#include <functional>
#include <iostream>
#include <chrono>

using namespace std::literals::chrono_literals;
using std::println, std::thread, std::function, std::cerr, std::this_thread::sleep_for, std::ref;

struct defer {
    const function<void ()>& cb;

    defer(const function<void()>& cb)
        : cb(cb) {}
};

struct condvar_t {
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

    enum class locked_result {
        unlocked,
        locked,
        error
    };

    locked_result locked() {
        switch (pthread_mutex_trylock(&mutex)) {
            case 0: {
                if (pthread_mutex_unlock(&mutex) != 0) {
                    return locked_result::error;
                }
                return locked_result::unlocked;
            }
            case EBUSY: {
                return locked_result::locked;
            }
            default: {
                return locked_result::error;
            }
        }
    }
};

volatile bool quit = false;
volatile bool worker_thread_error = false;
volatile bool worker_ready = false;

void thread_worker(condvar_t& cv) {
    do {
        if (pthread_mutex_lock(&cv.mutex) != 0) {
            perror("Error locking mutex from worker thread");
            worker_thread_error = true;
            return;
        }

        worker_ready = true;
        if (pthread_cond_wait(&cv.cond, &cv.mutex) != 0) {
            println(cerr, "pthread_cond_wait returned an error although documents to never return an error");
            worker_thread_error = true;
            return;
        }
        worker_ready = false;

        if (pthread_mutex_unlock(&cv.mutex) != 0) {
            perror("Error unlocking mutex from worker thread");
            worker_thread_error = true;
            return;
        }

        if (quit) {
            break;
        }

        println("Worker thread working!");
        sleep_for(999ms);
    } while (true);
}

int main(int argc, char* argv[]) {
    condvar_t cv;
    if (pthread_cond_init(&cv.cond, NULL) != 0) {
        perror("An error occurred initializing the condition variable");
        return EXIT_FAILURE;
    }

    defer([&]() {
        if (pthread_cond_destroy(&cv.cond) == EBUSY) {
            println(cerr, "Tried destroying condition variable while thread is waiting...");
        }
    });

    thread worker(thread_worker, ref(cv));
    while (!worker_ready) {
        sleep_for(0ms);
    }

    bool printed_still_working = false;
    for (int i = 0; i < 10; ++i) {
        if (worker_thread_error) {
            exit(EXIT_FAILURE);
        }

        if (!worker_ready) {
            if (!printed_still_working) {
                printed_still_working = true;
                println(cerr, "thread is still working...");
                sleep_for(1ms);
            }
            i--;
            continue;
        }
        printed_still_working = false;

        if (pthread_cond_signal(&cv.cond) != 0) {
            println(cerr, "pthread_cond_signal returned error although documented to never return an error.");
            exit(EXIT_FAILURE);
        }
        sleep_for(1s);
    }
    quit = true;
    while (!worker_ready) {
        sleep_for(0ms);
    }

    if (pthread_cond_signal(&cv.cond) != 0) {
        println(cerr, "pthread_cond_signal returned error although documented to never return an error.");
        exit(EXIT_FAILURE);
    }

    println("Done! Quiting...");
    worker.join();
    return EXIT_SUCCESS;
}
