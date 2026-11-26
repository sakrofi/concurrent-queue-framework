
#pragma once



#include <vector>
#include <cstddef>
#include <utility>
#include <limits>
#include <stdexcept>
#include <atomic>
#include <new> // hardware_destructuive_infrerence
#include <bit>

template<typename T>
class spsc_v1 {

public:


    // Exactly slots usable entries, plus one spare to distinguish full from empty.
    explicit spsc_v1(const size_t req_slots)
        :
            requested_(req_slots),
            capacity_(storage_size(req_slots)),
            mask_(capacity_ - 1),
            buffer_(capacity_){}

    using value_type = T;

    // producer
    bool try_push(const T& item) {

        // SPSC only this producer will write so relaxed
        const size_t write_idx = write_idx_.load(std::memory_order_relaxed);
        const size_t next_write_idx = next_idx(write_idx);


        // lazy load head
        if (next_write_idx - cached_read_idx_ > requested_) {
            // we assume its full
            cached_read_idx_ = read_idx_.load(std::memory_order_acquire);
            if (next_write_idx - cached_read_idx_ > requested_) {
                return false;
            }
        }


        // mask only touches buffer
        buffer_[write_idx & mask_] = item;
        write_idx_.store(next_write_idx, std::memory_order_release);
        return true;
    }


    // consumer
    bool try_pop(T& item) {

        // Only consumer will read in SPSC this will never change so relaxed
        const size_t read_idx = read_idx_.load(std::memory_order_relaxed);

        if (read_idx == cached_write_idx_) {
            cached_write_idx_ = write_idx_.load(std::memory_order_acquire);
            if (read_idx == cached_write_idx_) {
                return false;
            }
        }

        item = std::move(buffer_[read_idx & mask_]);

        const size_t next_head_idx = next_idx(read_idx);
        read_idx_.store(next_head_idx, std::memory_order_release);
        return true;
    }




private:

    // The ring no longer needs power-of-two storage or a bit mask.
    size_t next_idx(size_t idx) const {
        return idx + 1;
    }

    // Check that adding the spare slot is representable before allocating.
    static size_t storage_size(size_t req_slots) {
        if (req_slots == 0) {
            throw std::invalid_argument("SPSC capacity must be positive");
        }
        if (req_slots >= std::numeric_limits<size_t>::max()) {
            throw std::length_error("SPSC capacity is too large");
        }

        const size_t target = req_slots + 1;
        
        // Cant exceed max power of 2
        constexpr size_t max_power_of_two = std::numeric_limits<size_t>::max() / 2 + 1;
        if (target > max_power_of_two) {
            throw std::length_error("SPSC capacity exceeds maximum allowable power-of-two size");
        }
        return std::bit_ceil(target);
    }


    static constexpr std::size_t cacheLineSize =
    #if defined(__APPLE__) && defined(__aarch64__)
        128;
    #else
            64; // 64 bytes on x86/x64 and typical 64-byte cache-line targets
    #endif


    const size_t requested_;
    const size_t capacity_; // Storage slots, including the spare.
    const size_t mask_;
    alignas(cacheLineSize) std::atomic<size_t> read_idx_{0}; // next slot to read
    alignas(cacheLineSize) std::atomic<size_t> write_idx_{0};  // next slot to write
    alignas(cacheLineSize) size_t cached_read_idx_ {0};
    alignas(cacheLineSize) size_t cached_write_idx_ {0};

    std::vector<T> buffer_;
};







