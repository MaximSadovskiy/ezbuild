// Sl.h - STD library for ezbuild.hpp
#ifndef SL_CORE_H
#define SL_CORE_H

// Define SL_IMPLEMENTATION before including this file to include implementations of all files
//  #define SL_IMPLEMENTATION

// This file contains configuration macros, that you can change
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <functional>
#include <algorithm>
#include <new>
#include <utility>
#include <type_traits>
#include <cstddef>

// You can config this values
// By defining macro before including Sl.h
//  for example:
// # define SL_ALLOCATOR_MALLOC(size) my_custom_malloc(size)
// # include "Sl.h"
//
//--------------------------
// 0 == disable custom asserts for this library
#ifndef SL_ENABLE_ASSERT
#   define SL_ENABLE_ASSERT 1
#endif //SL_ENABLE_ASSERT

#ifndef SL_ARRAY_REALLOC
#   define SL_ARRAY_REALLOC(ptr, size) realloc((ptr), (size))
#endif // SL_ARRAY_REALLOC
#ifndef SL_ARRAY_FREE
#   define SL_ARRAY_FREE(ptr) free((ptr))
#endif // SL_ARRAY_FREE

// Set initial size of local array.
//  If size was excedeed, it will allocate more with ARRAY_REALLOC or Allocator
#ifndef SL_LOCAL_ARRAY_INIT_SIZE
#define SL_LOCAL_ARRAY_INIT_SIZE 16
#endif // SL_LOCAL_ARRAY_INIT_SIZE

#ifndef SL_ALLOCATOR_MALLOC
#   define SL_ALLOCATOR_MALLOC(size) malloc((size))
#endif // SL_ALLOCATOR_MALLOC
#ifndef SL_ALLOCATOR_FREE
#   define SL_ALLOCATOR_FREE(ptr) free((ptr))
#endif // SL_ALLOCATOR_FREE

#ifndef SL_GLOBAL_ALLOCATOR_INIT_SIZE
#   define SL_GLOBAL_ALLOCATOR_INIT_SIZE (1024 * 64)
#endif // SL_GLOBAL_ALLOCATOR_INIT_SIZE

#ifndef SL_ALLOCATOR_INIT_SIZE
#   define SL_ALLOCATOR_INIT_SIZE (1024 * 4)
#endif // SL_ALLOCATOR_INIT_SIZE

//---------------------------
#ifndef Sl_DEF
#define Sl_DEF
#endif // Sl_DEF

#ifndef SL_PRINTF_FORMATER
#   if defined(__GNUC__) || defined(__clang__)
#       define SL_PRINTF_FORMATER(fmt, args) __attribute__((format(printf, (fmt), (args))))
#   else
#       define SL_PRINTF_FORMATER(fmt, args)
#   endif
#endif // SL_PRINTF_FORMATER

#ifndef UNREACHABLE
#define UNREACHABLE(str) do { fprintf(stderr, "%s:%d: [UNREACHABLE]: %s\n", __FILE__, __LINE__, (str)); DEBUG_BREAK(); exit(1); } while(0)
#endif // UNREACHABLE

#ifndef TODO
#define TODO(str) do { fprintf(stderr, "%s:%d: [TODO] %s\n", __FILE__, __LINE__, (str)); DEBUG_BREAK(); exit(1); } while(0)
#endif // TODO

#ifndef DBG
#define DBG(...) do { fprintf(stdout, "%s:%d: [DEBUG] ", __FILE__, __LINE__); fprintf(stdout, __VA_ARGS__); fprintf(stdout, "\n"); } while(0)
#endif // DBG

#ifndef ARRAY_LEN
#define ARRAY_LEN(a) (sizeof((a)) / sizeof((a)[0]))
#endif // ARRAY_LEN

#ifndef STR_LIT_SIZE // Without NULL
#define STR_LIT_SIZE(str_lit) (sizeof(str_lit) - sizeof((str_lit)[0]))
#endif // STR_LIT_SIZE

#ifndef DEFER_RETURN
#define DEFER_RETURN(res) do { result = (res); goto end; } while(0)
#endif // DEFER_RETURN

#ifndef SL_CONSTEXPR
#   if __cplusplus >= 201703L
#       define SL_CONSTEXPR constexpr
#   else
#       define SL_CONSTEXPR
#   endif // __cplusplus >= 201703L
#endif // SL_CONSTEXPR

#ifndef SL_THREAD_LOCAL
#   if defined(_MSC_VER)
#       define SL_THREAD_LOCAL __declspec(thread)
#   elif defined(__GNUC__) || defined(__clang__)
#       if __STDC_VERSION__ >= 201112L || __cplusplus >= 201103L
#           define SL_THREAD_LOCAL thread_local
#       else
#           define SL_THREAD_LOCAL __thread
#       endif
#   else
#       warning "Cannot set SL_THREAD_LOCAL"
#       define SL_THREAD_LOCAL
#   endif
#endif // SL_THREAD_LOCAL

#ifndef ALIGNMENT
#define ALIGNMENT(val, alignment) ((alignment) == 0 ? (val) : (((val) + (alignment) - 1) / (alignment) * (alignment)))
#endif // ALIGNMENT

#ifndef DISABLE
#define DISABLE if(0)
#endif // DISABLE

#ifndef UNUSED
#define UNUSED(v) ((void)(v))
#endif // UNUSED

namespace Sl
{
    typedef uint8_t  u8;
    typedef uint16_t u16;
    typedef uint32_t u32;
    typedef uint64_t u64;
    typedef int8_t   s8;
    typedef int16_t  s16;
    typedef int32_t  s32;
    typedef int64_t  s64;
    typedef float    f32;
    typedef double   f64;
    typedef size_t   usize;
}

#if defined(_DEBUG)
    #if defined(_MSC_VER)
        extern void __cdecl __debugbreak(void);
        #define DEBUG_BREAK() __debugbreak()
    #elif ( (!defined(__NACL__)) && ((defined(__GNUC__) || defined(__clang__)) && (defined(__i386__) || defined(__x86_64__))) )
        #define DEBUG_BREAK() __asm__ __volatile__ ( "int $3\n\t" )
    #elif (defined(__GNUC__) || defined(__clang__)) && defined(__riscv)
        #define DEBUG_BREAK() __asm__ __volatile__ ( "ebreak\n\t" )
    #elif ( defined(__APPLE__) && (defined(__arm64__) || defined(__aarch64__)) )
        #define DEBUG_BREAK() __asm__ __volatile__ ( "brk #22\n\t" )
    #elif defined(__APPLE__) && defined(__arm__)
        #define DEBUG_BREAK() __asm__ __volatile__ ( "bkpt #22\n\t" )
    #elif defined(__386__) && defined(__WATCOMC__)
        #define DEBUG_BREAK() { _asm { int 0x03 } }
    #elif defined(HAVE_SIGNAL_H) && !defined(__WATCOMC__)
        #define DEBUG_BREAK() raise(SIGTRAP)
    #else
        #define DEBUG_BREAK()
    #endif
#else
    #define DEBUG_BREAK()
#endif //_DEBUG

#define ASSERT(condition, text)\
    Sl::assert_default_(!!(condition), __FILE__, __LINE__, (text))

#define ASSERT_DEBUG(condition)\
    Sl::assert_debug_(!!(condition), __FILE__, __LINE__, #condition)

#define ASSERT_TRUE(condition)\
    Sl::assert_default_(!!(condition), __FILE__, __LINE__, "Expression \"" #condition "\" was false, but expected to be true.")

#define ASSERT_FALSE(condition)\
    Sl::assert_default_(!(condition), __FILE__, __LINE__, "Expression \"" #condition "\" was true, but expected to be false.")

#define ASSERT_EQUALS(condition1, condition2)\
    Sl::assert_default_((condition1) == (condition2), __FILE__, __LINE__, "Expression \"" #condition1 " == " #condition2 "\" was false.")

#define ASSERT_NOT_NULL(condition)\
    Sl::assert_default_((condition), __FILE__, __LINE__, "Expression \"" #condition "\" was null.")

namespace Sl
{
    struct Allocator;
    Sl_DEF void memory_set(void* src, u8 data, usize size) noexcept;
    Sl_DEF void memory_zero(void* src, usize size) noexcept;
    Sl_DEF void memory_copy(void* dest, usize dest_size, const void* src, usize src_size) noexcept;
    Sl_DEF ptrdiff_t memory_compare(const void* ptr1, usize ptr1_size, const void* ptr2, usize ptr2_size) noexcept;
    Sl_DEF bool memory_equals(const void* ptr1, usize ptr1_size, const void* ptr2, usize ptr2_size) noexcept;
    Sl_DEF usize memory_strlen(const char* ptr) noexcept;
    Sl_DEF usize memory_wstrlen(const wchar_t* ptr) noexcept; // returns size in bytes
    Sl_DEF void* memory_format(Allocator& allocator, usize& size_out, const char* format, ...) noexcept SL_PRINTF_FORMATER(3, 4);
    Sl_DEF void* memory_format(Allocator& allocator, usize& size_out, const char* format, va_list args) noexcept;
    Sl_DEF void* memory_duplicate(Allocator& allocator, const void* ptr) noexcept; // also puts NULL at the end
    Sl_DEF void* memory_duplicate(Allocator& allocator, const void* ptr, usize size) noexcept;

    // Use macros ASSERT and ASSERT_DEBUG
    Sl_DEF void assert_default_(bool condition, const char* file_name, int line, const char* text) noexcept;
    Sl_DEF void assert_debug_(bool condition, const char* file_name, int line, const char* text) noexcept;

    // Base class for snapshot type erasure (used by Allocator virtual interface)
    struct SnapshotBase
    {
        virtual ~SnapshotBase() = default;
    };

    // Template snapshot wrapper - use Snapshot<YourData> instead of inheriting
    template<typename T>
    struct Snapshot : SnapshotBase
    {
        T data;
    };

    // If you want to use custom allocator, you must extend from this base class
    //  or you can use already implemented ones below
    struct Allocator
    {
        virtual ~Allocator() = default;

        virtual void* allocate(usize size, u16 alignment = sizeof(void*)) = 0;
        virtual void* reallocate(void* ptr, usize old_size, usize new_size, u16 alignment = sizeof(void*)) = 0;
        virtual SnapshotBase* snapshot() = 0;
        virtual void rewind(SnapshotBase* snapshot) = 0;
        virtual void reset() = 0;
        virtual void cleanup() = 0;
        virtual void display_content() = 0;
    };

    template <typename T>
    struct Array
    {
    protected:
        T* _data;
        usize _capacity;
        usize _count;
        Allocator* _allocator; // Optional, if set: it will allocate memory from this allocator istead of SL_ARRAY_REALLOC
        float grow_rate;
    public:
        static constexpr usize INVALID_INDEX = (usize)-1;

        Array(Allocator* allocator = nullptr, float grow_rate_in = 2.0f)
        {
            ASSERT_DEBUG(grow_rate_in > 1.0f);
            grow_rate = grow_rate_in > 1.0f ? grow_rate_in : 2.0f;
            _allocator = allocator;
            _data = nullptr;
            _capacity = 0;
            _count = 0;
        }

        // Transfers ownership without destroying the elements.
        // Note: Array intentionally has no destructor; call cleanup() manually.
        T* release() noexcept
        {
            T* data = _data;
            _data = nullptr;
            _capacity = 0;
            _count = 0;
            return data;
        }

        // Arrays own their storage; copying performs a deep copy.
        Array(const Array& other) noexcept : Array(other._allocator, other.grow_rate)
        {
            if (other._count == 0 || other._data == nullptr) return;

            reserve(other._count);
            ASSERT(_capacity >= other._count, "Array copy allocation failed");
            if (_capacity < other._count) return;

            for (usize i = 0; i < other._count; ++i) {
                ::new (_data + i) T(other._data[i]);
                ++_count;
            }
        }

        Array& operator=(const Array& other) noexcept
        {
            if ((void*) this == (void*) &other) return *this;

            if (_allocator != nullptr && _allocator == other._allocator && _capacity >= other._count) {
                clear();
                grow_rate = other.grow_rate;
                if (other._count == 0 || other._data == nullptr) return *this;

                for (usize i = 0; i < other._count; ++i) {
                    ::new (_data + i) T(other._data[i]);
                    ++_count;
                }
                return *this;
            }

            cleanup();
            _allocator = other._allocator;
            grow_rate = other.grow_rate;

            if (other._count == 0 || other._data == nullptr) return *this;

            reserve(other._count);
            ASSERT(_capacity >= other._count, "Array copy assignment allocation failed");
            if (_capacity < other._count) return *this;

            for (usize i = 0; i < other._count; ++i) {
                ::new (_data + i) T(other._data[i]);
                ++_count;
            }
            return *this;
        }

        Array(Array&& other) noexcept
        {
            _data = other._data;
            _capacity = other._capacity;
            _count = other._count;
            _allocator = other._allocator;
            grow_rate = other.grow_rate;
            other._data = nullptr;
            other._capacity = 0;
            other._count = 0;
        }

        Array& operator=(Array&& other) noexcept
        {
            if ((void*) this != (void*) &other) {
                cleanup();
                _data = other._data;
                _capacity = other._capacity;
                _count = other._count;
                _allocator = other._allocator;
                grow_rate = other.grow_rate;
                other._data = nullptr;
                other._capacity = 0;
                other._count = 0;
            }
            return *this;
        }

        template<typename... Args>
        void push(Args&&... args) noexcept
        {
            resize(_count + 1);
            ASSERT(_count + 1 <= _capacity, "Array::push allocation failed");
            if (_count + 1 > _capacity) return;
            ::new (_data + _count) T(std::forward<Args>(args)...);
            ++_count;
        }

        void push_many(const T* new_data, usize new_count) noexcept
        {
            ASSERT(new_data != nullptr || new_count == 0, "Cannot push null array");
            if (new_count == 0) return;

            bool is_aliased = false;
            usize aliased_offset = 0;
            if (_data != nullptr) {
                const uintptr_t src = (uintptr_t)new_data;
                const uintptr_t begin = (uintptr_t)_data;
                const uintptr_t end = (uintptr_t)(_data + _count);
                if (src >= begin && src < end) {
                    is_aliased = true;
                    aliased_offset = (usize)(new_data - _data);
                }
            }

            resize(this->_count + new_count);
            ASSERT(this->_count + new_count <= _capacity, "Array::push_many allocation failed");
            if (this->_count + new_count > _capacity) return;

            if (is_aliased) new_data = _data + aliased_offset;

            for (usize i = 0; i < new_count; ++i)
                ::new (_data + _count + i) T(new_data[i]);
            _count += new_count;
        }

        T* data() const { return _data; };
        usize capacity() const { return _capacity; };
        usize count() const { return _count; };
        Allocator* allocator() const { return _allocator; }
        void set_allocator(Allocator* allocator)
        {
            cleanup();
            _allocator = allocator;
        }

        T& get(usize index) noexcept
        {
            ASSERT(_count > index, "Index out of range");
            return _data[index];
        }

        T& get_unsafe(usize index) noexcept
        {
            return _data[index];
        }

        void remove_unordered(usize index) noexcept
        {
            ASSERT(_count > 0 && index < _count, "Index out of range");
            if (_count == 0 || index >= _count) return;

            // I don't know what's std::vector devs were smoking
            if (index != _count - 1) {
                _data[index] = std::move(_data[_count - 1]);
                _data[_count - 1].~T();
                --_count;
            } else {
                _data[index].~T();
                --_count;
            }
        }

        template<typename Function>
        void forEach(Function&& func) noexcept {
            for (usize i = 0; i < _count; ++i) {
                func(_data[i]);
            }
        }

        template<typename Function>
        void forEachIndexed(Function&& func) noexcept {
            for (usize i = 0; i < _count; ++i) {
                func(i, _data[i]);
            }
        }

        T& first() noexcept { return get(0); }
        T& last() noexcept { return get(_count - 1); }
        bool is_empty() noexcept { return _count < 1; }
        bool is_valid_index(usize index) const noexcept { return index < _count; }

        usize find_first(T val) const
        {
            for (usize i = 0; i < _count; ++i) {
                if (_data[i] == val) return i;
            }
            return INVALID_INDEX;
        }
        usize find_last(T val) const
        {
            usize index = INVALID_INDEX;
            for (usize i = 0; i < _count; ++i) {
                if (_data[i] == val) index = i;
            }
            return index;
        }

        template<typename... Args>
        Array& operator<<(Args&&... args) noexcept { push(std::forward<Args>(args)...); return *this; }
        bool contains(T val) const { return find_first(val) != INVALID_INDEX; }
        T& operator[](usize index) noexcept { return get(index); }
        const T& operator[](usize index) const noexcept { return _data[index]; }
        T* begin() noexcept { return _data; }
        const T* begin() const noexcept { return _data; }
        T* end() noexcept { return _data + _count; }
        const T* end() const noexcept { return _data + _count; }
        usize size_of_t() const noexcept { return ALIGNMENT(sizeof(T), alignof(T)); }

        T pop() noexcept
        {
            ASSERT(_count > 0, "Cannot pop from empty array");
            T result = std::move(_data[_count - 1]);
            _data[--_count].~T();
            return result;
        }

        // Ensures capacity for at least needed_capacity elements. Does not shrink.
        void resize(usize needed_capacity) noexcept
        {
            if (needed_capacity <= _capacity) return;

            usize new_capacity = _capacity == 0 ? 32 : _capacity;
            while (new_capacity < needed_capacity) {
                const usize next = (usize)((double)new_capacity * (double)grow_rate);
                new_capacity = next > new_capacity ? next : new_capacity + 1;
            }

            grow(new_capacity);
        }

        // Sets capacity to exactly needed_capacity when growing. Shrinking is ignored.
        void reserve(usize needed_capacity) noexcept
        {
            if (needed_capacity <= _capacity) return;
            grow(needed_capacity);
        }

        void set_data(T* data)
        { // Use it, if you know what you are doing
            _data = data;
        }

        void set_count(usize count)
        { // Use it, if you know what you are doing
            ASSERT(count <= _capacity, "Count cannot be bigger than allocated capacity");
            _count = count;
        }

        void set_capacity(usize capacity)
        { // Use it, if you know what you are doing
            _capacity = capacity;
        }

        void reverse() noexcept
        {
            if (_count < 2) return;

            usize left = 0;
            usize right = _count - 1;

            while (left < right) {
                std::swap(_data[left], _data[right]);
                ++left;
                --right;
            }
        }

        void memzero() noexcept
        {
            if (_data) memory_zero(_data, _capacity * ALIGNMENT(sizeof(T), alignof(T)));
        }

        void clear() noexcept
        {
            for (usize i = 0; i < _count; ++i) {
                _data[i].~T();
            }
            _count = 0;
        }

        void cleanup() noexcept
        {
            clear();
            if (!_allocator) SL_ARRAY_FREE(_data);
            _data = nullptr;
            _capacity = 0;
        }

    private:
        void grow(usize new_capacity) noexcept
        {
            const usize stride = size_of_t();
            T* new_data;
            if (_allocator)
                new_data = (T*)_allocator->allocate(new_capacity * stride, (u16)alignof(T));
            else
                new_data = (T*)SL_ARRAY_REALLOC(nullptr, new_capacity * stride);
            if (new_data == nullptr) {
                ASSERT(new_data != nullptr, "Array::grow allocation failed");
                return;
            }

            for (usize i = 0; i < _count; ++i) {
                ::new (new_data + i) T(std::move(_data[i]));
                _data[i].~T();
            }
            if (!_allocator) SL_ARRAY_FREE(_data);

            _data = new_data;
            _capacity = new_capacity;
        }

    };

    static_assert(SL_LOCAL_ARRAY_INIT_SIZE > 0ll, "Provide correct size");
    
    template<typename T>
    class LocalArray
    {
        private:
        T* _data;
        alignas(alignof(T)) u8 _storage[SL_LOCAL_ARRAY_INIT_SIZE * sizeof(T)];
        usize _count;
        usize _allocated_capacity;
        bool _is_heap_allocated; // True if allocated with SL_ARRAY_REALLOC or Allocator
        Allocator* _allocator; // Optional, if set: it will allocate memory from this allocator istead of SL_ARRAY_REALLOC
    public:
        LocalArray(Allocator* allocator = nullptr)
        {
            _data = (T*) &_storage;
            _count = 0;
            _allocated_capacity = 0;
            _is_heap_allocated = false;
            _allocator = allocator;
        }

        ~LocalArray() noexcept
        {
            clear();
            heap_free();
        }

        LocalArray(const LocalArray&) = delete;
        LocalArray& operator=(const LocalArray&) = delete;

        LocalArray(LocalArray&& other) noexcept
        {
            move_elements_from(std::move(other));
        }

        LocalArray& operator=(LocalArray&& other) noexcept
        {
            if ((void*) this != (void*) &other) {
                clear();
                heap_free();
                _data = (T*) &_storage;
                _count = 0;
                _allocated_capacity = 0;
                _is_heap_allocated = false;
                _allocator = other._allocator;

                move_elements_from(std::move(other));
            }
            return *this;
        }

        inline T* data() { return _data; }
        inline usize allocated_capacity() const { return _allocated_capacity; }
        inline bool is_heap_allocated() const { return _is_heap_allocated; }
        inline usize count() const { return _count; }
        inline usize capacity() const
        {
            return _is_heap_allocated ? _allocated_capacity : (usize)SL_LOCAL_ARRAY_INIT_SIZE;
        }

        // Use it, if you know what you doing
        inline void set_count(usize count)
        {
            ASSERT(!is_heap_allocated() || count <= _allocated_capacity,
                "Count cannot be bigger than allocated count");
            ASSERT(is_heap_allocated() || count <= SL_LOCAL_ARRAY_INIT_SIZE,
                "Count cannot be bigger than storage amount");
            _count = count;
        }

        template<typename... Args>
        void push(Args&&... args) noexcept
        {
            if (_count + 1 > capacity()) grow_to(_count + 1);
            ASSERT(_count + 1 <= capacity(), "LocalArray::push allocation failed");
            if (_count + 1 > capacity()) return;
            ::new (_data + _count) T(std::forward<Args>(args)...);
            ++_count;
        }

        T& get(usize index) noexcept
        {
            ASSERT(_count > index, "Index out of range");
            return _data[index];
        }

        T& get_unsafe(usize index) noexcept
        {
            return _data[index];
        }
        T& operator[](usize index) noexcept { return get(index); }

        bool is_valid_index(usize index) const noexcept { return index < _count; }
        bool is_empty() noexcept { return _count < 1; }
        T& first() noexcept { return get(0); }
        T& last() noexcept { return get(_count - 1); }
        T* begin() noexcept { return _data; }
        T* end() noexcept { return _data + _count; }

        // Does not shrink
        void resize(usize needed_capacity) noexcept
        {
            if (needed_capacity > capacity()) grow_to(needed_capacity);
        }

        T pop() noexcept
        {
            ASSERT(_count > 0, "Cannot pop from empty array");
            T result = std::move(_data[_count - 1]);
            _data[--_count].~T();
            return result;
        }

        void remove_unordered(usize index) noexcept
        {
            ASSERT(_count > 0 && index < _count, "Index out of range");
            if (_count == 0 || index >= _count) return;

            if (index != _count - 1) {
                _data[index] = std::move(_data[_count - 1]);
                _data[_count - 1].~T();
            } else {
                _data[index].~T();
            }
            --_count;                
        }

        void reverse() noexcept
        {
            if (_count < 2) return;

            usize left = 0;
            usize right = _count - 1;

            while (left < right) {
                std::swap(_data[left], _data[right]);
                ++left;
                --right;
            }
        }

        template<typename Function>
        void forEach(Function&& func) noexcept {
            for (usize i = 0; i < _count; ++i) {
                func(_data[i]);
            }
        }

        template<typename Function>
        void forEachIndexed(Function&& func) noexcept {
            for (usize i = 0; i < _count; ++i) {
                func(i, _data[i]);
            }
        }

        void clear() noexcept
        {
            for (usize i = 0; i < _count; ++i) {
                _data[i].~T();
            }
            _count = 0;
        }

        void cleanup() noexcept
        {
            clear();
            heap_free();
            _data = (T*) &_storage;
            _is_heap_allocated = false;
            _allocated_capacity = 0;
        }

        void memzero() noexcept
        {
            ASSERT(_data != nullptr, "Data cannot be null, since it must point to _storage or allocated block");
            usize size = size_of_t();
            if (is_heap_allocated())
                size *= _allocated_capacity;
            else
                size *= SL_LOCAL_ARRAY_INIT_SIZE;
            memory_zero(_data, size);
        }
        usize size_of_t() const noexcept { return ALIGNMENT(sizeof(T), alignof(T)); }

    private:
        // Move-constructs this array from other. If other uses inline storage,
        // the elements are actually moved into *this* inline storage, because
        // _data must always point to the storage owned by this object.
        void move_elements_from(LocalArray&& other) noexcept
        {
            if (other._is_heap_allocated) {
                _data = other._data;
                _count = other._count;
                _allocated_capacity = other._allocated_capacity;
                _is_heap_allocated = true;
            } else {
                _data = (T*) &_storage;
                _count = 0;
                _allocated_capacity = 0;
                _is_heap_allocated = false;
                while (_count < other._count) {
                    ::new (_data + _count) T(std::move(other._data[_count]));
                    other._data[_count].~T();
                    ++_count;
                }
            }

            _allocator = other._allocator;
            other._data = (T*) &other._storage;
            other._count = 0;
            other._allocated_capacity = 0;
            other._is_heap_allocated = false;
        }

        void heap_free() noexcept
        {
            if (!_is_heap_allocated || _allocator) return;
            SL_ARRAY_FREE(_data);
        }

        void grow_to(usize needed_capacity) noexcept
        {
            usize new_capacity = capacity() == 0 ? 32 : capacity();
            while (new_capacity < needed_capacity) {
                const usize next = new_capacity * 2;
                new_capacity = next > new_capacity ? next : new_capacity + 1;
            }

            const usize stride = size_of_t();
            T* new_data;
            if (_allocator)
                new_data = (T*)_allocator->allocate(new_capacity * stride, (u16)alignof(T));
            else
                new_data = (T*)SL_ARRAY_REALLOC(nullptr, new_capacity * stride);

            ASSERT(new_data != nullptr, "LocalArray::grow_to allocation failed");
            if (new_data == nullptr) return;

            for (usize i = 0; i < _count; ++i) {
                ::new (new_data + i) T(std::move(_data[i]));
                _data[i].~T();
            }

            heap_free();
            _data = new_data;
            _allocated_capacity = new_capacity;
            _is_heap_allocated = true;
        }

    };

    Sl_DEF Allocator* get_global_allocator() noexcept;
    Sl_DEF void set_global_allocator(Allocator& allocator) noexcept;
    // Deallocates global allocator. You don't need to call it before calling set_global_allocator(), it will be done for you
    Sl_DEF void cleanup_global_allocator() noexcept;
    // Allocates some memory from the global allocator. 0 alignment equals no alignment
    Sl_DEF void* temp_alloc(usize size, u16 alignment = sizeof(void*)) noexcept;
    // Make a "snapshot" of current state of the global allocator,
    //  in order to restore it later (basically deallocates used resources) by calling temp_end(snapshot);
    Sl_DEF SnapshotBase* temp_begin() noexcept;
    // Restores state of the global allocator of when temp_begin() was called
    //  (!!! This doesnt actually free's any resources)
    Sl_DEF void temp_end(SnapshotBase* snapshot) noexcept;
    // Resets (but not free's!!) global allocator
    //  Only recomended if you know that you not use resources allocated by global allocator.
    //  Some ezbuild.h functions uses global_allocator, for example to strdup file names.
    // Better do:
    //   SnapshotBase* snapshot = temp_begin();
    //   {
    //     // do some temporary allocations...
    //   }
    //   temp_end(snapshot);
    //
    // Or:
    //   {
    //      ScopedAllocator temp; // will call temp_end() at the end of the scope automatically
    //      // do some temporary allocations...
    //   }
    Sl_DEF void temp_reset() noexcept;

    // Saves state of the local/global allocator in the Constructor and restores state at the Destructor.
    struct ScopedAllocator
    {
        Allocator* _allocator_ref;
        SnapshotBase* _snapshot;

        ScopedAllocator(Allocator& allocator)
        {
            _allocator_ref = &allocator;
            _snapshot = _allocator_ref->snapshot();
        }
        ScopedAllocator()
        {
            _allocator_ref = get_global_allocator();
            _snapshot = _allocator_ref->snapshot();
        }
        ~ScopedAllocator()
        {
            _allocator_ref->rewind(_snapshot);
        }
        ScopedAllocator(const ScopedAllocator&) = delete;
        ScopedAllocator& operator=(const ScopedAllocator&) = delete;
    };

    struct ArenaSnapshotData
    {
        usize region_index = 0;
        usize index = 0;
    };
    using ArenaSnapshot = Snapshot<ArenaSnapshotData>;

    struct ArenaRegion
    {
        char* data = nullptr;
        usize cursor = 0;
        usize capacity = 0;
    };

    struct ArenaAllocator : Allocator
    {
    private:
        Array<ArenaRegion> _regions;
        usize _current_region_index;
        usize _region_size;
    public:
        ArenaAllocator(usize default_region_size = SL_ALLOCATOR_INIT_SIZE)
        {
            _region_size = default_region_size;
            _current_region_index = 0;
        }

        inline Array<ArenaRegion>& regions() { return _regions; }
        inline usize current_region_index() { return _current_region_index; }
        inline usize region_size() { return _region_size; }

        void* allocate(usize size, u16 alignment = sizeof(void*)) override;
        void* reallocate(void* ptr, usize old_size, usize new_size, u16 alignment = sizeof(void*)) override;
        SnapshotBase* snapshot() override;
        void rewind(SnapshotBase* snapshot) override;
        void reset() override;
        void cleanup() override;
        void display_content() override;
    };

    struct LinearSnapshotData
    {
        usize index = 0;
    };
    using LinearSnapshot = Snapshot<LinearSnapshotData>;
    struct LinearAllocator : Allocator
    {
        char* data;
        usize cursor;
        usize total_size;

        LinearAllocator(usize total_size = SL_ALLOCATOR_INIT_SIZE)
        {
            this->data = nullptr;
            this->cursor = 0;
            this->total_size = total_size;
        }

        void* allocate(usize size, u16 alignment = sizeof(void*)) override;
        void* reallocate(void* ptr, usize old_size, usize new_size, u16 alignment = sizeof(void*)) override;
        SnapshotBase* snapshot() override;
        void rewind(SnapshotBase* snapshot) override;
        void reset() override;
        void cleanup() override;
        void display_content() override;
    };

    struct StackSnapshotData
    {
        void* current = nullptr;
    };
    using StackSnapshot = Snapshot<StackSnapshotData>;
    struct StackAllocator : Allocator
    {
        void* begin;
        void* end;
        void* current;
        usize total_size;

        StackAllocator(usize total_size = SL_ALLOCATOR_INIT_SIZE)
        {
            this->begin = nullptr;
            this->current = nullptr;
            this->end = nullptr;
            this->total_size = total_size;
        }
        void* allocate(usize size, u16 alignment = sizeof(void*)) override;
        void* reallocate(void* ptr, usize old_size, usize new_size, u16 alignment = sizeof(void*)) override;
        SnapshotBase* snapshot() override;
        void rewind(SnapshotBase* snapshot) override;
        void reset() override;
        void cleanup() override;
        void display_content() override;
    };

    typedef struct PoolChunk {
        struct PoolChunk* next;
    } PoolChunk;
    struct PoolSnapshotData
    {
        PoolChunk* current_chunk = nullptr;
        usize available_chunks = 0;
    };
    using PoolSnapshot = Snapshot<PoolSnapshotData>;
    struct PoolAllocator : Allocator
    {
        PoolChunk* root;
        PoolChunk* pool;
        usize available_chunks; // Number of chunks left in the free list (0 == exhausted)
        usize chunk_count;
        usize chunk_size;

        PoolAllocator(usize chunk_count = 32, usize chunk_size = SL_ALLOCATOR_INIT_SIZE / 32)
        {
            ASSERT_DEBUG(chunk_size >= sizeof(PoolChunk));
            this->root = nullptr;
            this->pool = nullptr;
            this->available_chunks = 0;
            this->chunk_count = chunk_count;
            this->chunk_size = chunk_size;
        }

        void* allocate(usize size, u16 alignment = sizeof(void*)) override; // Alignment is ignore in this one
        void* reallocate(void* ptr, usize old_size, usize new_size, u16 alignment = sizeof(void*)) override;
        SnapshotBase* snapshot() override;
        void rewind(SnapshotBase* snapshot) override;
        void reset() override;
        void cleanup() override;
        void display_content() override;
    };

    // 0 = Not equals, 1.. = Equals
    typedef Sl::u64(*Hasher_fn) (Sl::u64 seed, const void* key, Sl::usize key_len);

        // * Hasher function is required to just hash the raw bytes
    // * Hash_fn in the template is optional function that will be called, when hashing is needed
    //  it will give callback to hasher, so you can decide what members and how you want to hash you class
    Sl_DEF u64 hasher_fn_default(u64 seed, const void* key, usize key_len);

    struct HashMapOptions
    {
        // Capacity of hashmap is always power of 2
        u32 initial_size = 32;
        float max_load = 0.80f;
        float grow_factor = 2.0f;
        Hasher_fn hasher = hasher_fn_default;
        u64 seed = 0;
        // Optional. If set: it will allocate memory from this allocator for Array table
        Allocator* allocator = nullptr;
    };

    // Detects a static K::hash(u64 seed, const K& key, Hasher_fn callback).
    template<typename T>
    struct HashMapHasStaticHash
    {
        template<typename U>
        static auto test(int) -> decltype(
            U::hash(std::declval<u64>(), std::declval<const T&>(), std::declval<Hasher_fn>()),
            std::true_type{});
        template<typename>
        static std::false_type test(...);
        static constexpr bool value = decltype(test<T>(0))::value;
    };


    template<typename K, typename V, u64(*Hash_fn)(u64 seed, const K& key, Hasher_fn callback) = nullptr>
    class HashMap {
        struct Info {
            u64 hash;
            usize index;
        };
        struct Entry {
            K key;
            V value;
            u64 hash;
        };
    public:
        static const u64 FREE_HASH        = 0;
        static const u64 DEAD_HASH        = 1;
        static const u64 FIRST_VALID_HASH = 2;
    public:
        Array<Entry> _table;
        size_t _count;
        Hasher_fn _hasher;
        usize _seed;
        float _max_load;
        float _grow_factor;

        HashMap(HashMapOptions opt = {}) noexcept
        {
            _count = 0;
            _hasher = opt.hasher != nullptr ? opt.hasher : hasher_fn_default;
            _seed = opt.seed;
            _max_load = opt.max_load;
            if (!(_max_load > 0.0f && _max_load <= 1.0f)) _max_load = 0.80f;
            _grow_factor = opt.grow_factor;
            if (!(_grow_factor > 1.0f)) _grow_factor = 2.0f;
            _table.set_allocator(opt.allocator);

            usize new_capacity =
                is_power_of_two(opt.initial_size)
                    ? opt.initial_size
                    : next_power_of_two(opt.initial_size);
            if (new_capacity < 2) new_capacity = 2;

            _table.reserve(new_capacity);
            ASSERT(_table.capacity() >= new_capacity, "HashMap initial allocation failed");
            if (_table.capacity() < new_capacity) return;

            for (usize i = 0; i < new_capacity; ++i)
                ::new (_table.data() + i) Entry{ K{}, V{}, FREE_HASH };
            _table.set_count(new_capacity);
        }

        HashMap(const HashMap& other) noexcept
            : _table(other._table),
              _count(0),
              _hasher(other._hasher),
              _seed(other._seed),
              _max_load(other._max_load),
              _grow_factor(other._grow_factor)
        {
            if (_table.capacity() >= other._table.count()) {
                _table.set_count(other._table.count());
                _count = other._count;
            }
        }

        HashMap(HashMap&& other) noexcept
            : _table(std::move(other._table)),
              _count(other._count),
              _hasher(other._hasher),
              _seed(other._seed),
              _max_load(other._max_load),
              _grow_factor(other._grow_factor)
        {
            other._count = 0;
        }

        HashMap& operator=(const HashMap& other) noexcept
        {
            if ((void*) this == (void*) &other) return *this;

            cleanup();
            _table = other._table;
            if (_table.capacity() >= other._table.count()) {
                _table.set_count(other._table.count());
                _count = other._count;
            } else {
                _count = 0;
            }
            _hasher = other._hasher;
            _seed = other._seed;
            _max_load = other._max_load;
            _grow_factor = other._grow_factor;
            return *this;
        }

        HashMap& operator=(HashMap&& other) noexcept
        {
            if ((void*) this == (void*) &other) return *this;

            cleanup();
            _table = std::move(other._table);
            _count = other._count;
            other._count = 0;
            _hasher = other._hasher;
            _seed = other._seed;
            _max_load = other._max_load;
            _grow_factor = other._grow_factor;
            return *this;
        }

        // Note: HashMap intentionally has no destructor; call cleanup() manually.
        bool is_empty() const noexcept { return _count == 0; }

        bool contains(const K& key) noexcept { return get(key) != nullptr; }

        template<typename... Args>
        void insert(K key, Args&&... args) noexcept
        {
            const usize old_capacity = _table.capacity();
            const usize load_limit = (_max_load >= 1.0f) ? old_capacity : scaled_capacity(old_capacity, _max_load);
            if (_count + 1 > load_limit) grow();
            ASSERT(_table.capacity() > 0, "HashMap has no table capacity");

            auto capacity = _table.capacity();
            auto _hash = hash(key);
            auto _index = _hash & (capacity - 1);

            for (usize i = 0; i < capacity; ++i) {
                usize probe = (_index + i) % capacity;
                auto& slot = _table[probe];
                if (slot.hash == _hash && slot.key == key) {
                    slot.value.~V();
                    ::new (&slot.value) V(std::forward<Args>(args)...);
                    return;
                }
                if (slot.hash < FIRST_VALID_HASH) {
                    slot.key.~K();
                    slot.value.~V();
                    ::new (&slot.key) K(std::move(key));
                    ::new (&slot.value) V(std::forward<Args>(args)...);
                    slot.hash = _hash;
                    ++_count;
                    return;
                }
            }

            ASSERT(_table.capacity() > old_capacity, "HashMap insert could not grow");
            if (_table.capacity() <= old_capacity) return;
            grow();
            insert(std::move(key), std::forward<Args>(args)...);
        }

        V* operator[](const K& key) noexcept { return get(key); }

        V* get(const K& key) noexcept
        {
            auto capacity = _table.capacity();
            auto _hash = hash(key);
            auto _index = _hash & (capacity - 1);

            for (usize i = 0; i < capacity; ++i) {
                usize probe = (_index + i) % capacity;
                auto& slot = _table[probe];
                if (slot.hash == FREE_HASH) return nullptr;
                if (slot.hash == _hash && slot.key == key)
                    return &slot.value;
            }
            return nullptr;
        }

        bool remove(const K& key) noexcept
        {
            auto capacity = _table.capacity();
            auto _hash = hash(key);
            auto _index = _hash & (capacity - 1);

            for (size_t i = 0; i < capacity; ++i) {
                usize probe = (_index + i) % capacity;
                Entry& slot = _table[probe];

                if (slot.hash == FREE_HASH) return false;
                if (slot.hash == _hash && slot.key == key) {
                    slot.hash = DEAD_HASH;
                    --_count;
                    slot.key.~K();
                    slot.value.~V();
                    ::new (&slot.key) K{};
                    ::new (&slot.value) V{};
                    return true;
                }
            }
            return false;
        }

        template<typename Function>
        void forEach(Function&& func) const noexcept {
            for (size_t i = 0; i < _table.capacity(); ++i) {
                const Entry& slot = _table[i];
                if (slot.hash >= FIRST_VALID_HASH) func(slot.key, slot.value);
            }
        }

        inline u64 hash(const K& key) const noexcept
        {
            u64 res;
            if SL_CONSTEXPR (Hash_fn != nullptr) {
                res = Hash_fn(_seed, key, _hasher);
            } else {
                res = hash_impl(key, std::integral_constant<bool, HashMapHasStaticHash<K>::value>{});
            }
            if (res < FIRST_VALID_HASH) res += FIRST_VALID_HASH;
            return res;
        }

        void grow() noexcept
        {
            const usize old_capacity = _table.capacity();
            usize new_capacity = scaled_capacity(old_capacity, _grow_factor);
            if (!is_power_of_two(new_capacity))
                new_capacity = next_power_of_two(new_capacity);
            if (new_capacity <= old_capacity)
                new_capacity = next_power_of_two(old_capacity + 1);

            Array<Entry> new_table {_table.allocator()};
            new_table.reserve(new_capacity);
            ASSERT(new_table.capacity() >= new_capacity, "HashMap::grow allocation failed");
            if (new_table.capacity() < new_capacity) return;

            for (usize i = 0; i < new_table.capacity(); ++i)
                ::new (new_table.data() + i) Entry{ K{}, V{}, FREE_HASH };
            new_table.set_count(new_table.capacity());

            _count = 0;
            for (usize i = 0; i < _table.capacity(); ++i) {
                auto& slot = _table[i];
                if (slot.hash >= FIRST_VALID_HASH) {
                    const bool inserted = insert_inner(new_table, std::move(slot.key), std::move(slot.value));
                    ASSERT_DEBUG(inserted);
                    if (!inserted) {
                        new_table.cleanup();
                        _count = 0;
                        for (usize j = 0; j < _table.capacity(); ++j)
                            if (_table[j].hash >= FIRST_VALID_HASH) ++_count;
                        return;
                    }
                }
            }

            const usize final_capacity = new_table.capacity();
            const usize final_count = new_table.count();

            _table.cleanup();
            _table.set_data(new_table.release()); // transfer ownership
            _table.set_capacity(final_capacity);
            _table.set_count(final_count);
        }

        void clear() noexcept
        {
            for (usize i = 0; i < _table.capacity(); ++i) {
                auto& slot = _table[i];
                if (slot.hash >= FIRST_VALID_HASH) {
                    slot.key.~K();
                    slot.value.~V();
                    ::new (&slot.key) K{};
                    ::new (&slot.value) V{};
                    slot.hash = FREE_HASH;
                }
            }
            _count = 0;
        }

        void cleanup() noexcept
        {
            _count = 0;
            _table.set_count(_table.capacity());
            _table.cleanup();
        }
    private:
        static usize scaled_capacity(usize capacity, float factor) noexcept
        {
            const long double max_value = static_cast<long double>((usize)-1);
            const long double scaled = static_cast<long double>(capacity) * static_cast<long double>(factor);
            if (scaled <= 0.0L) return 0;
            if (scaled >= max_value) return (usize)-1;
            return static_cast<usize>(scaled);
        }

        static constexpr bool is_power_of_two(usize n) noexcept
        {
            return n > 0 && (n & (n - 1)) == 0;
        }

        static constexpr usize next_power_of_two(usize n) noexcept
        {
            if (n <= 1) return 2;
            n--;
            n |= n >> 1;
            n |= n >> 2;
            n |= n >> 4;
            n |= n >> 8;
            n |= n >> 16;
            if SL_CONSTEXPR (sizeof(usize) > 4) n |= n >> 32;
            return n + 1;
        }

        u64 hash_impl(const K& key, std::true_type) const noexcept
        {
            return K::hash(_seed, key, _hasher);
        }

        u64 hash_impl(const K& key, std::false_type) const noexcept
        {
            return _hasher(_seed, &key, sizeof(key));
        }

        bool insert_inner(Array<Entry>& table, K&& key, V&& value) noexcept
        {
            auto capacity = table.capacity();
            auto _hash = hash(key);
            auto _index = _hash & (capacity - 1);
            for (usize i = 0; i < capacity; ++i) {
                usize probe = (_index + i) % capacity;
                auto& slot = table[probe];

                if (slot.hash < FIRST_VALID_HASH) {
                    slot.key.~K();
                    slot.value.~V();
                    ::new (&slot.key) K(std::move(key));
                    ::new (&slot.value) V(std::move(value));
                    slot.hash = _hash;
                    ++_count;
                    return true;
                }
            }
            return false;
        }
    };

    enum LogLevel {
        LOG_EMPTY = 0, // EMPTY = doesn't print it's level (but others do). It continues an already printed message
        LOG_TRACE,
        LOG_INFO,
        LOG_WARNING,
        LOG_ERROR,
        LOG_DISABLE
    };
    // log_set_min_level() compares levels numerically, so the declaration order here IS the severity order
    static_assert(LOG_TRACE < LOG_INFO && LOG_INFO < LOG_WARNING && LOG_WARNING < LOG_ERROR && LOG_ERROR < LOG_DISABLE,
                  "LogLevel must be ordered by severity, because minimum level filtering relies on it");

    // call this functions
    Sl_DEF void log(const char* const format, ...) SL_PRINTF_FORMATER(1, 2); // LOG_EMPTY
    Sl_DEF void log_level(LogLevel level, const char* const format, ...) SL_PRINTF_FORMATER(2, 3);
    Sl_DEF void log_trace(const char* const format, ...) SL_PRINTF_FORMATER(1, 2);
    Sl_DEF void log_info(const char* const format, ...) SL_PRINTF_FORMATER(1, 2);
    Sl_DEF void log_warning(const char* const format, ...) SL_PRINTF_FORMATER(1, 2);
    Sl_DEF void log_error(const char* const format, ...) SL_PRINTF_FORMATER(1, 2);

    typedef void (*Logger_handler)(LogLevel level, const char* const format, va_list args);

    Sl_DEF void log_set_current(Logger_handler log);
    Logger_handler log_get_current();

    // Here's already implemented log function.
    // You can still create a custom one, and then set it using: log_set_current(your_log_function)
    Sl_DEF void logger_default(LogLevel level, const char* const format, va_list args);
    Sl_DEF void logger_colored(LogLevel level, const char* const format, va_list args);
    Sl_DEF void logger_muted(LogLevel level, const char* const format, va_list args);

    // Minimum level: everything below it is skipped before it reaches the logger handler.
    // LOG_DISABLE skips everything, LOG_EMPTY (the default) prints everything
    Sl_DEF void log_set_min_level(LogLevel level);
    LogLevel log_get_min_level();

    // Tells if a message of this level would be printed with the current minimum level
    Sl_DEF bool log_level_enabled(LogLevel level);

    // Single entry point of all logging: filters by the minimum level and then calls the current logger handler.
    // Custom variadic loggers (report_error() in ezbuild, for example) must call this instead of calling
    // the handler directly, otherwise they silently bypass the minimum level
    Sl_DEF void log_va(LogLevel level, const char* const format, va_list args);

    // Useful for changing log for current scope, for example: if you want to mute logger.
    struct ScopedLogger
    {
        ScopedLogger(Logger_handler new_logger) {
            saved_logger = log_get_current();
            log_set_current(new_logger);
        }
        ~ScopedLogger() {
            log_set_current(saved_logger);
        }
        ScopedLogger(const ScopedLogger&) = delete;
        ScopedLogger& operator=(const ScopedLogger&) = delete;
        Logger_handler saved_logger;
    };

    // Same as ScopedLogger, but instead of replacing the logger it raises the minimum level for the current scope.
    // The logger itself (default/colored/custom) is kept untouched
    struct ScopedLogMinLevel
    {
        ScopedLogMinLevel(LogLevel min_level) {
            saved_level = log_get_min_level();
            log_set_min_level(min_level);
        }
        ~ScopedLogMinLevel() {
            log_set_min_level(saved_level);
        }
        ScopedLogMinLevel(const ScopedLogMinLevel&) = delete;
        ScopedLogMinLevel& operator=(const ScopedLogMinLevel&) = delete;
        LogLevel saved_level;
    };

    #define SV_LIT(str_lit) StrView(str_lit, sizeof(str_lit) - sizeof(str_lit[0]))
    #define SV_FORMAT "%.*s"
    #define SV_ARG(sv) (int)((sv).size), (sv).data
    struct StrView
    {
        const char* data;
        usize size;

        static constexpr usize INVALID_INDEX = (usize)-1;

        StrView(const char* str, usize size);
        StrView(const char* str);
        StrView();
        StrView sub_view(usize start_index, usize end_index);
        StrView chop_left(usize count) noexcept;
        StrView chop_right(usize count) noexcept;
        StrView chop_left_by_delimeter(StrView delim) noexcept;
        StrView chop_right_by_delimeter(StrView delim) noexcept;
        usize trim() noexcept;
        usize trim_left() noexcept;
        usize trim_right() noexcept;
        usize trim_left_char(char ch) noexcept;
        usize trim_right_char(char ch) noexcept;
        bool equals(StrView sv) const noexcept;
        bool starts_with(StrView prefix) const noexcept;
        bool ends_with(StrView suffix) const noexcept;
        bool contains(char ch) const noexcept;
        bool contains(StrView word) const noexcept;
        bool split_by_char(LocalArray<StrView>& array_out, char character) const noexcept;
        usize find_first(char ch) const noexcept;
        usize find_first(StrView word) const noexcept;
        usize find_first_until(char ch, char until) const noexcept;
        usize find_last(char ch) const noexcept;
        usize find_last(StrView word) const noexcept;
        usize find_last_until(char ch, char until) const noexcept;
        usize find_first_of_chars(StrView chars) const noexcept;
        usize find_last_of_chars(StrView chars) const noexcept;
        s32 compare(StrView sv) const noexcept;
        char first() const noexcept;
        char last() const noexcept;
        usize at(usize index) const noexcept;
        bool is_empty() const noexcept;
        bool is_valid_index(usize index) const noexcept;
        bool contains_non_ascii_char() const noexcept;
        bool operator==(const StrView& right) const noexcept;
        bool operator!=(const StrView& right) const noexcept;
        static u64 hash(u64 seed, const StrView& key, Hasher_fn callback);
    };

    // String view with extra metadata: null-termination and wide bytes.
    struct NullStrView : StrView
    {
        bool is_null_terminated;
        bool is_wide;

        static constexpr usize INVALID_INDEX = StrView::INVALID_INDEX;

        NullStrView()
            : StrView(), is_null_terminated(false), is_wide(false)
        {}

        NullStrView(const NullStrView& other) = default;
        NullStrView(const StrView& other)
            : StrView(other), is_null_terminated(false), is_wide(false)
        {}

        NullStrView(const char* str, usize size_, bool null_terminated = false, bool wide = false)
            : StrView(str, size_), is_null_terminated(null_terminated), is_wide(wide)
        {}

        NullStrView(const char* str)
            : StrView(str), is_null_terminated(true), is_wide(false)
        {}

        NullStrView(const wchar_t* wstr)
            : StrView(static_cast<const char*>(static_cast<const void*>(wstr)), memory_wstrlen(wstr)), is_null_terminated(true), is_wide(true)
        {}

        NullStrView& operator=(const NullStrView& other) = default;

        StrView to_string_view() const noexcept
        {
            return static_cast<StrView>(*this);
        }

        NullStrView sub_view(usize start_index, usize end_index)
        {
            ASSERT_TRUE(start_index <= end_index && end_index <= size);
            NullStrView sub{data + start_index, end_index - start_index};
            sub.is_wide = is_wide;
            sub.is_null_terminated = (end_index == size && is_null_terminated);
            return sub;
        }

        NullStrView chop_left(usize count) noexcept
        {
            if (count > size) { ASSERT_TRUE(size >= count); count = size; }
            const usize old_size = size;

            NullStrView chopped{data, count};
            chopped.is_wide = is_wide;
            chopped.is_null_terminated = (count == old_size && is_null_terminated);

            data += count;
            size -= count;
            return chopped;
        }

        NullStrView chop_right(usize count) noexcept
        {
            if (count > size) { ASSERT_TRUE(size >= count); count = size; }

            NullStrView chopped{data + (size - count), count};
            chopped.is_wide = is_wide;
            chopped.is_null_terminated = (count > 0 && is_null_terminated);

            if (count > 0) {
                size -= count;
                is_null_terminated = false;
            }
            return chopped;
        }

        NullStrView chop_left_by_delimeter(StrView delim) noexcept
        {
            ASSERT_TRUE(!delim.is_empty());

            usize pos = find_first(delim);
            if (pos == INVALID_INDEX) {
                NullStrView copy = *this;
                data = nullptr;
                size = 0;
                is_null_terminated = false;
                is_wide = false;
                return copy;
            }

            const usize old_size = size;
            NullStrView chopped{data, pos + delim.size};
            chopped.is_wide = is_wide;
            chopped.is_null_terminated = (pos + delim.size == old_size && is_null_terminated);

            data += pos + delim.size;
            size -= pos + delim.size;
            return chopped;
        }

        NullStrView chop_right_by_delimeter(StrView delim) noexcept
        {
            ASSERT_TRUE(!delim.is_empty());

            usize pos = find_last(delim);
            if (pos == INVALID_INDEX) {
                NullStrView copy = *this;
                data = nullptr;
                size = 0;
                is_null_terminated = false;
                is_wide = false;
                return copy;
            }

            NullStrView chopped{data + pos, size - pos};
            chopped.is_wide = is_wide;
            chopped.is_null_terminated = is_null_terminated;

            size = pos;
            is_null_terminated = false;
            return chopped;
        }

        usize trim_left_char(char ch) noexcept
        {
            usize trimed_count = 0;
            while (size > 0 && *data == ch) {
                ++trimed_count;
                ++data;
                --size;
            }
            return trimed_count;
        }

        usize trim_right_char(char ch) noexcept
        {
            usize trimed_count = 0;
            while (size > 0 && *(data + size - 1) == ch) {
                ++trimed_count;
                --size;
            }
            if (trimed_count > 0) is_null_terminated = false;
            return trimed_count;
        }

        usize trim_left() noexcept { return trim_left_char(' '); }
        usize trim_right() noexcept { return trim_right_char(' '); }

        usize trim() noexcept
        {
            usize total = 0;
            total += trim_left();
            total += trim_right();
            return total;
        }
    };

    #define SB_FORMAT "%.*s"
    #define SB_ARG(sv) (int)((sv).count()), (sv).data()
    struct StrBuilder : Array<char>
    {
        StrBuilder(Allocator* allocator = nullptr)
        {
            _allocator = allocator;
        }

        StrBuilder& append(char ch) noexcept;
        StrBuilder& append(const char* str, usize size) noexcept;
        StrBuilder& append(StrView str) noexcept;
        StrBuilder& append_escaped(StrView command, bool force_escape = false); // Usefull for paths
        StrBuilder& append_null(bool update_count = true) noexcept;
        StrBuilder& appendf(const char* format, ...) noexcept SL_PRINTF_FORMATER(2, 3);
        StrBuilder& align(u16 alignment) noexcept;
        StrBuilder& reset() noexcept;
        StrBuilder& cleanup() noexcept;
        Allocator* current_allocator() const noexcept;
        char* to_cstring_alloc(Allocator* allocator = nullptr) const noexcept;
        StrView to_string_view() const noexcept;
        // If append_null is true (default), appends null terminator(s) while keeping logical count.
        // If append_null is false, the builder is assumed to already be null-terminated.
        NullStrView to_null_string_view(bool is_wide = false, bool append_null = true) noexcept;
        StrBuilder& copy_from(const StrBuilder& other) noexcept;
        StrBuilder& operator<<(StrView str) noexcept; // calls append_escaped()
        StrBuilder& operator<<(const char* str) noexcept; // calls append_escaped()
        StrBuilder& operator<<(char val) noexcept;
        StrBuilder& operator<<(int val) noexcept;
        StrBuilder& operator<<(long val) noexcept;
        StrBuilder& operator<<(long long val) noexcept;
        StrBuilder& operator<<(unsigned val) noexcept;
        StrBuilder& operator<<(unsigned long val) noexcept;
        StrBuilder& operator<<(unsigned long long val) noexcept;
        StrBuilder& operator<<(double val) noexcept;
        bool operator==(const StrBuilder& other) noexcept;
        static u64 hash(u64 seed, const StrBuilder& key, Hasher_fn callback);
    };

    // Example:
    //    auto relPtr  = REL_PTR(int, arr, 123);
    //    auto origPtr = relPtr[arr]; // returns 123
    #define REL_PTR(RelativeT, base, ptr)\
        Sl::RelPtr<decltype(base), decltype(ptr), RelativeT>((base), (ptr))

    // RelativeT must be signed numeric type, since you want to know offset from left and right
	template <typename BasePtrT, typename PtrT, typename RelativeT = int32_t>
	struct RelPtr
	{
		RelativeT _relative_index = 0;
		RelPtr(const BasePtrT base_ptr, const PtrT ptr)
		{
    		const ptrdiff_t offset = ((ptrdiff_t)ptr) - ((ptrdiff_t)base_ptr);

            const auto bits = sizeof(RelativeT) * 8;
            const s64 max_offset = (bits >= 64) ? INT64_MAX : ((1ll << (bits - 1)) - 1);
            const s64 min_offset = (bits >= 64) ? INT64_MIN : (-(1ll << (bits - 1)));
    		ASSERT(offset <= max_offset && offset >= min_offset,
    		    "Offset exceded max size of relative_index type, change RelativeT to a bigger size");

            _relative_index = offset;
		}

		PtrT to_normal(const BasePtrT base_ptr) const noexcept
		{
			return (PtrT) ((ptrdiff_t) base_ptr + (ptrdiff_t)_relative_index);
		}

		PtrT operator[](const BasePtrT base_ptr) const noexcept
		{
    		return to_normal(base_ptr);
		}
	};

    template<typename F>
    class Defer__ {
        F f;
    public:
        ~Defer__() { f(); }
        explicit Defer__(F func) : f(func) {}
    };

    template<typename F>
    Defer__<F> make_defer(F f) { return Defer__<F>(f); }

    #ifndef DEFER_CONCAT
    #  define DEFER_CONCAT(a, b) a ## b
    #endif
    #ifndef DEFER_CONCAT_EXPAND
    #  define DEFER_CONCAT_EXPAND(a, b) DEFER_CONCAT(a, b)
    #endif
    #ifndef SL_DEFER_UNIQUE
    #  if defined(__COUNTER__)
    #    define SL_DEFER_UNIQUE __COUNTER__
    #  else
    #    define SL_DEFER_UNIQUE __LINE__
    #  endif
    #endif
    #define defer(code) \
        auto DEFER_CONCAT_EXPAND(defer, SL_DEFER_UNIQUE) = \
            Sl::make_defer([&]() { code; })
} // namespace Sl

#ifdef SL_IMPLEMENTATION
namespace Sl
{
    static SL_THREAD_LOCAL Allocator* _global_alloc = nullptr;
    static SL_THREAD_LOCAL Logger_handler logger_handler = logger_default;
    static SL_THREAD_LOCAL LogLevel logger_min_level = LOG_EMPTY;

    Allocator* get_global_allocator() noexcept
    {
        if (_global_alloc == nullptr) {
            static SL_THREAD_LOCAL ArenaAllocator _default_global_alloc(SL_GLOBAL_ALLOCATOR_INIT_SIZE);
            _global_alloc = &_default_global_alloc;
        }
        return _global_alloc;
    }

    void set_global_allocator(Allocator& new_allocator) noexcept
    {
        get_global_allocator()->cleanup();
        _global_alloc = &new_allocator;
    }

    void cleanup_global_allocator() noexcept
    {
        get_global_allocator()->cleanup();
    }

    void* temp_alloc(usize size, u16 alignment) noexcept
    {
        return get_global_allocator()->allocate(size, alignment);
    }

    SnapshotBase* temp_begin() noexcept
    {
        return get_global_allocator()->snapshot();
    }

    void temp_end(SnapshotBase* snapshot) noexcept
    {
        get_global_allocator()->rewind(snapshot);
    }

    void temp_reset() noexcept
    {
        get_global_allocator()->reset();
    }

    void memory_copy(void* dest, usize dest_size, const void* src, usize src_size) noexcept;

    void log(const char* const format, ...);

    void* LinearAllocator::allocate(usize size, u16 alignment)
    {
        if (data == nullptr) {
            if (total_size == 0) total_size = SL_GLOBAL_ALLOCATOR_INIT_SIZE;
            const usize aligned_first = ALIGNMENT(size, alignment);
            const auto allocated_size = std::max(total_size, aligned_first);
            this->total_size = allocated_size;
            this->data = (char*)SL_ALLOCATOR_MALLOC(allocated_size);
            ASSERT_DEBUG(data != nullptr);
            if (data == nullptr) return nullptr; // allocation failed, cursor stays 0
        }
        ASSERT(cursor <= total_size, "Cursor went past total size (possible memory corruption)");

        uintptr_t ptr_value = ALIGNMENT((uintptr_t)data + cursor, alignment);
        if (ptr_value + size > (uintptr_t)data + total_size)
            return (void*)NULL;

        void* new_ptr = (void*)ptr_value;
        cursor = ptr_value - (uintptr_t)data + size;
        return new_ptr;
    }

    void* LinearAllocator::reallocate(void* ptr, usize old_size, usize new_size, u16 alignment)
    {
        if (new_size == 0) return nullptr;
        void* new_ptr = allocate(new_size, alignment);
        ASSERT(new_ptr != nullptr, "LinearAllocator::reallocate allocation failed");
        if (ptr == nullptr) return new_ptr;

        memory_copy(new_ptr, new_size, ptr, old_size);
        return new_ptr;
    }

    void LinearAllocator::reset()
    {
        cursor = 0;
    }

    void LinearAllocator::cleanup()
    {
        SL_ALLOCATOR_FREE(data);
        data = nullptr;
        cursor = 0;
        total_size = 0;
    }

    void LinearAllocator::rewind(SnapshotBase* _snapshot)
    {
        if (_snapshot == nullptr) return;
        LinearSnapshot* snapshot = static_cast<LinearSnapshot*>(_snapshot);
        this->cursor = snapshot->data.index;
    }

    SnapshotBase* LinearAllocator::snapshot()
    {
        auto current_cursor = cursor;
        auto* snapshot = (LinearSnapshot*) temp_alloc(sizeof(LinearSnapshot));
        ASSERT_NOT_NULL(snapshot);
        ::new (snapshot) LinearSnapshot;

        snapshot->data.index = current_cursor;
        return snapshot;
    }

    void LinearAllocator::display_content()
    {
        log("|---------------------\n");
        log("|Linear allocator:\n");
        log("|---------------------\n");
        log("|  capacity: %zu\n", total_size);
        log("|  cursor: %zu\n", cursor);
        log("|---------------------\n");
    }

    void* StackAllocator::allocate(usize size, u16 alignment)
    {
        if (begin == nullptr) {
            if (total_size < 1) total_size = SL_GLOBAL_ALLOCATOR_INIT_SIZE;
            const usize aligned_first = ALIGNMENT(size, alignment);
            const auto alloc_size = std::max(total_size, aligned_first);
            begin = (char*)SL_ALLOCATOR_MALLOC(alloc_size);
            ASSERT_DEBUG(begin != nullptr);
            if (begin == nullptr) return nullptr; // allocation failed
            this->total_size = alloc_size;
            this->current = this->begin;
            this->end = ((char*)this->begin) + alloc_size;
        }

        current = (void*)ALIGNMENT((usize)current, alignment);
        if ((char*)current + size > end)
            return nullptr;

        void* ptr = (void*)current;
        current = (char*)current + size;
        return ptr;
    }

    void* StackAllocator::reallocate(void* ptr, usize old_size, usize new_size, u16 alignment)
    {
        if (new_size == 0) return nullptr;
        void* new_ptr = allocate(new_size, alignment);
        ASSERT(new_ptr != nullptr, "StackAllocator::reallocate allocation failed");
        if (ptr == nullptr) return new_ptr;

        memory_copy(new_ptr, new_size, ptr, old_size);
        return new_ptr;
    }

    SnapshotBase* StackAllocator::snapshot()
    {
        if (this->begin == nullptr || this->end == nullptr)  // initilize memory if empty
            allocate(0, 0);

        auto* current_ptr = this->current;
        auto* snapshot = (StackSnapshot*) temp_alloc(sizeof(StackSnapshot));
        ASSERT_NOT_NULL(snapshot);
        ::new (snapshot) StackSnapshot;

        if (current_ptr == nullptr) current_ptr = this->begin;
        snapshot->data.current = current_ptr;
        return snapshot;
    }

    void StackAllocator::rewind(SnapshotBase* _snapshot)
    {
        if (_snapshot == nullptr) return;
        StackSnapshot* snapshot = static_cast<StackSnapshot*>(_snapshot);

        ASSERT_TRUE(snapshot->data.current >= (void*)this->begin);
        ASSERT_TRUE(snapshot->data.current <= (void*)this->end);
        this->current = snapshot->data.current;
    }

    void StackAllocator::reset()
    {
        current = begin;
    }

    void StackAllocator::cleanup()
    {
        SL_ALLOCATOR_FREE(begin);
        begin = nullptr;
        end = nullptr;
        current = nullptr;
    }

    void StackAllocator::display_content()
    {
        log("|---------------------\n");
        log("|Stack allocator:\n");
        log("|---------------------\n");
        log("|  current: %p\n", current);
        log("|  begin: %p\n", begin);
        log("|  end: %p\n", end);
        log("|---------------------\n");
    }

    void* PoolAllocator::allocate(usize size, u16 alignment)
    {
        UNUSED(alignment);
        if (this->root == nullptr) {
            if(this->chunk_count < 1) this->chunk_count = 32;
            if(this->chunk_size < 1) this->chunk_size = SL_GLOBAL_ALLOCATOR_INIT_SIZE / 32;
            const usize total_size = (usize)chunk_count * (usize)chunk_size;
            this->pool = nullptr;
            this->root = (PoolChunk*)SL_ALLOCATOR_MALLOC(total_size);
            ASSERT_DEBUG(this->root != nullptr);
            if (this->root == nullptr) return (void*)NULL;

            reset();
        }
        ASSERT(chunk_size >= size, "Requested size bigger than chunk size of Pool");
        ASSERT(chunk_count > 0, "Chunk count must be bigger than 0");
        ASSERT(chunk_size > 0, "Chunk size must be bigger than 0");

        // pool == nullptr means "not initialized" here, exhaustion is tracked by available_chunks
        if (pool == NULL
            || available_chunks == 0
            || size > chunk_size
            || chunk_count == 0
            || chunk_size == 0
        )
            return (void*)NULL;

        PoolChunk* ptr = pool;
        pool = ptr->next;
        --available_chunks;
        return ptr;
    }

    void* PoolAllocator::reallocate(void* ptr, usize old_size, usize new_size, u16 alignment)
    {
        if (new_size == 0) return nullptr;
        void* new_ptr = allocate(new_size, alignment);
        ASSERT(new_ptr != nullptr, "PoolAllocator::reallocate allocation failed");
        if (ptr == nullptr) return new_ptr;

        memory_copy(new_ptr, new_size, ptr, old_size);
        return new_ptr;
    }

    SnapshotBase* PoolAllocator::snapshot()
    {
        if (this->root == nullptr) allocate(0, 0); // initilize memory

        // pool may legitimately be null when the pool is exhausted, keep it as is.
        PoolChunk* current_chunk = this->pool;
        const usize available = this->available_chunks;

        auto* snapshot = (PoolSnapshot*) temp_alloc(sizeof(PoolSnapshot));
        ASSERT_NOT_NULL(snapshot);
        ::new (snapshot) PoolSnapshot;

        snapshot->data.current_chunk = current_chunk;
        snapshot->data.available_chunks = available;
        return snapshot;
    }

    void PoolAllocator::rewind(SnapshotBase* _snapshot)
    {
        if (_snapshot == nullptr) return;

        PoolSnapshot* snapshot = static_cast<PoolSnapshot*>(_snapshot);
        this->pool = snapshot->data.current_chunk;
        this->available_chunks = snapshot->data.available_chunks;
    }

    void PoolAllocator::reset()
    {
        const usize total_size = chunk_count * chunk_size;
        ASSERT(chunk_count > 0, "Chunk count must be bigger than 0");
        ASSERT(chunk_size > 0, "Chunk size must be bigger than 0");

        pool = root;
        available_chunks = root != nullptr ? chunk_count : 0;
        PoolChunk* current_block = pool;
        if (!current_block) return;

        for (usize i = chunk_size; i < total_size; i += chunk_size)
        {
            current_block->next = static_cast<PoolChunk*>(static_cast<void*>(reinterpret_cast<char*>(root) + i));
            current_block = current_block->next;
        }
        current_block->next = NULL;
    }

    void PoolAllocator::cleanup()
    {
        SL_ALLOCATOR_FREE(root);
        root = nullptr;
        pool = nullptr;
        available_chunks = 0;
    }

    void PoolAllocator::display_content()
    {
        // @TODO not really useful, must traverse all chunks
        log("|---------------------\n");
        log("|Pool allocator:\n");
        log("|---------------------\n");
        log("|  chunk_count: %zu\n", chunk_count);
        log("|  chunk_size: %zu\n", chunk_size);
        log("|  current_chunk: %p\n", (void*)pool);
        log("|  root_chunk: %p\n", (void*)root);
        log("|---------------------\n");
    }

    void* ArenaAllocator::allocate(usize size, u16 alignment)
    {
        const usize align = alignment == 0 ? 1 : (usize)alignment;

        ArenaRegion* region = NULL;
        bool found_region = false;
        for (usize i = this->_current_region_index; i < _regions.count(); ++i) {
            ArenaRegion* r = &_regions.get(i);

            if (r->data == NULL) {
                region = r;
                this->_current_region_index = i;
                found_region = true;
                break;
            }

            // Alignment must be applied to the ABSOLUTE address (data + cursor),
            // otherwise any alignment bigger than the malloc alignment is violated.
            const uintptr_t begin = (uintptr_t)r->data;
            const uintptr_t aligned_ptr = ALIGNMENT(begin + r->cursor, align);
            if (aligned_ptr + size <= begin + r->capacity) {
                region = r;
                this->_current_region_index = i;
                found_region = true;
                break;
            }
        }
        if (!found_region) {
            _regions.push(ArenaRegion{});
            if (_regions.count() == 0) return NULL; // could not even create a region
            region = &_regions.last();
            this->_current_region_index = _regions.count() - 1;
        }

        if (region->data == NULL) {
            usize allocated_size = size + (align > 1 ? align : 0);
            allocated_size = std::max(allocated_size, _region_size);
            if (allocated_size == 0) allocated_size = 1;

            region->cursor = 0;
            region->capacity = allocated_size;
            region->data = (char*)SL_ARRAY_REALLOC(nullptr, allocated_size);
            ASSERT_DEBUG(region->data != nullptr);
            if (region->data == nullptr) {
                region->capacity = 0;
                return NULL;
            }
        }

        const uintptr_t begin = (uintptr_t)region->data;
        const uintptr_t aligned_ptr = ALIGNMENT(begin + region->cursor, align);
        if (aligned_ptr + size > begin + region->capacity)
            return NULL; // not enough free space left in this region

        region->cursor = (usize)(aligned_ptr - begin) + size;
        return (void*)aligned_ptr;
    }

    void* ArenaAllocator::reallocate(void* ptr, usize old_size, usize new_size, u16 alignment)
    {
        if (new_size == 0) return nullptr;
        void* new_ptr = allocate(new_size, alignment);
        ASSERT(new_ptr != nullptr, "ArenaAllocator::reallocate allocation failed");
        if (ptr == nullptr) return new_ptr;

        memory_copy(new_ptr, new_size, ptr, old_size);
        return new_ptr;
    }

    void ArenaAllocator::reset()
    {
        for (auto& region : _regions) {
            region.cursor = 0;
        }
        _current_region_index = 0;
    }

    void ArenaAllocator::cleanup()
    {
        for (auto& region : _regions) {
            SL_ARRAY_FREE(region.data);
            region.data = nullptr;
            region.cursor = 0;
            region.capacity = 0;
        }
        _regions.cleanup();
        _current_region_index = 0;
    }

    void ArenaAllocator::rewind(SnapshotBase* _snapshot)
    {
        if (_snapshot == nullptr) return;
        ArenaSnapshot* snapshot = static_cast<ArenaSnapshot*>(_snapshot);

        if (snapshot->data.region_index < _regions.count()) {
            auto& region = _regions[snapshot->data.region_index];
            region.cursor = snapshot->data.index;
            _current_region_index = snapshot->data.region_index;
            for (usize i = snapshot->data.region_index + 1; i < _regions.count(); ++i)
                _regions[i].cursor = 0;
        }
    }

    SnapshotBase* ArenaAllocator::snapshot()
    {
        if (_regions.count() < 1) allocate(0, 0); // initilize regions if empty

        // Capture the state BEFORE temp_alloc(): temp_alloc allocates from this very
        // arena when it's the global allocator and may switch to another region.
        const usize region_index = _current_region_index;
        const usize region_cursor = region_index < _regions.count() ? _regions[region_index].cursor : 0;

        ArenaSnapshot* snapshot = (ArenaSnapshot*) temp_alloc(sizeof(ArenaSnapshot), (u16)alignof(ArenaSnapshot));
        ASSERT_NOT_NULL(snapshot);
        ::new (snapshot) ArenaSnapshot;
        snapshot->data.region_index = region_index;
        snapshot->data.index = region_cursor;
        return snapshot;
    }

    void ArenaAllocator::display_content()
    {
        u32 iter = 0;
        log("|---------------------\n");
        log("|Arena allocator:\n");
        log("|---------------------\n");
        for (auto& region : _regions) {
            log("|-region %d", iter++);
            if (iter - 1 == _current_region_index) log(" <--");
            log("\n");
            log("|  capacity: %zu\n", region.capacity);
            log("|  cursor: %zu\n", region.cursor);
            log("|---------------------\n");
        }
    }

    StrBuilder& StrBuilder::append(const char* str, usize size) noexcept
    {
        if (size > 0 && str) {
            push_many(str, size);
        }
        return *this;
    }

    StrBuilder& StrBuilder::append(char ch) noexcept
    {
        append(&ch, sizeof(ch));
        return *this;
    }

    StrBuilder& StrBuilder::append_null(bool update_count) noexcept
    {
        const usize before = _count;
        append("\0", 1);
        if (!update_count && _count == before + 1) _count -= 1;
        return *this;
    }

    StrBuilder& StrBuilder::append(StrView str) noexcept
    {
        if (str.data) {
            append(str.data, str.size);
        }
        return *this;
    }

    StrBuilder& StrBuilder::append_escaped(StrView command, bool force_escape)
    {
        if (command.size == 0) return *this;
        if (!force_escape && command.find_first_of_chars(" \t\n\v\"") == StrView::INVALID_INDEX) {
            // no need to quote
            append(command.data, command.size);
        } else {
            reserve(_count + command.size + 2);
            usize backslashes = 0;
            append("\"", 1);
            for (usize i = 0; i < command.size; ++i) {
                char x = command.data[i];
                if (x == '\\') {
                    backslashes += 1;
                } else {
                    if (x == '\"') {
                        for (usize k = 0; k < 1+backslashes; ++k) {
                            append('\\');
                        }
                    }
                    backslashes = 0;
                }
                append(x);
            }
            for (usize i = 0; i < backslashes; ++i) {
                append('\\');
            }
            append('"');
        }
        return *this;
    }

    StrBuilder& StrBuilder::align(u16 alignment) noexcept
    {
        usize aligned_size = ALIGNMENT(_count, alignment) - _count;
        for (; aligned_size > 0; --aligned_size) {
            append_null();
        }
        return *this;
    }

    StrBuilder& StrBuilder::reset() noexcept
    {
        Array::clear();
        return *this;
    }

    StrBuilder& StrBuilder::cleanup() noexcept
    {
        Array::cleanup();
        return *this;
    }

    StrBuilder& StrBuilder::appendf(const char* format, ...) noexcept
    {
        if (!format) {
            ASSERT_DEBUG(format);
            return *this;
        }

        va_list args;
        va_start(args, format);
        va_list args_copy;
        va_copy(args_copy, args);
        const int needed = vsnprintf(nullptr, 0, format, args_copy);
        va_end(args_copy);

        if (needed > 0) {
            const usize size = (usize)needed;
            reserve(_count + size);
            char stack_buf[1024];
            char* buf = stack_buf;
            char* heap_buf = nullptr;

            if (size + 1 > sizeof(stack_buf)) {
                heap_buf = (char*)SL_ALLOCATOR_MALLOC(size + 1);
                if (heap_buf == nullptr) {
                    va_end(args);
                    return *this;
                }
                buf = heap_buf;
            }

            va_copy(args_copy, args);
            const int written = vsnprintf(buf, size + 1, format, args_copy);
            va_end(args_copy);
            if (written > 0) {
                const usize written_size = (usize)written < size ? (usize)written : size;
                append(buf, written_size);
            }

            if (heap_buf != nullptr) SL_ALLOCATOR_FREE(heap_buf);
        }
        va_end(args);
        return *this;
    }

    Allocator* StrBuilder::current_allocator() const noexcept
    {
        return _allocator;
    }

    char* StrBuilder::to_cstring_alloc(Allocator* allocator) const noexcept
    {
        Allocator* a = allocator ? allocator : _allocator;
        if (!a) a = get_global_allocator();
        if (!a) { ASSERT_DEBUG(a); return nullptr; }
        char* str = (char*)a->allocate(_count + 1);
        if (!str) {
            ASSERT_DEBUG(str);
            return nullptr;
        }
        if (_data && _count > 0) memory_copy(str, _count, _data, _count);
        str[_count] = '\0';
        return str;
    }

    Sl::StrView StrBuilder::to_string_view() const noexcept
    {
        return Sl::StrView(_data, _count * sizeof(char));
    }

    Sl::NullStrView StrBuilder::to_null_string_view(bool is_wide, bool append_null) noexcept
    {
        if (append_null) {
            const usize terminator_count = is_wide ? sizeof(wchar_t) : 1;
            const usize needed_capacity = _count + terminator_count;
            reserve(needed_capacity);
            ASSERT(_capacity >= needed_capacity, "StrBuilder::to_null_string_view: allocation failed");

            if (_data != nullptr) {
                _data[_count] = '\0';
                if (is_wide) {
                    for (s32 i = 1; i < sizeof(wchar_t); ++i)
                        _data[_count + i] = '\0';
                }
            }
        }

        if (_data == nullptr) return Sl::NullStrView{};
        return Sl::NullStrView(_data, _count * sizeof(char), true, is_wide);
    }

    StrBuilder& StrBuilder::operator<<(StrView str) noexcept
    {
        append_escaped(str);
        return *this;
    }

    StrBuilder& StrBuilder::operator<<(const char* str) noexcept
    {
        append_escaped(str);
        return *this;
    }

    StrBuilder& StrBuilder::operator<<(char val) noexcept
    {
        append(val);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(int val) noexcept
    {
        char buf[64];
        sprintf(buf, "%d", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(long val) noexcept
    {
        char buf[64];
        sprintf(buf, "%ld", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(long long val) noexcept
    {
        char buf[128];
        sprintf(buf, "%lld", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(unsigned val) noexcept
    {
        char buf[64];
        sprintf(buf, "%u", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(unsigned long val) noexcept
    {
        char buf[64];
        sprintf(buf, "%lu", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(unsigned long long val) noexcept
    {
        char buf[64];
        sprintf(buf, "%llu", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::operator<<(double val) noexcept
    {
        char buf[128];
        sprintf(buf, "%.17g", val);
        append(buf);
        return *this;
    }
    StrBuilder& StrBuilder::copy_from(const StrBuilder& other) noexcept
    {
        if (this == &other) return *this;

        resize(other._capacity);
        if (other._count == 0) { Array::clear(); return *this; }

        ASSERT(_capacity >= other._count, "StrBuilder::copy_from allocation failed");
        if (_capacity < other._count) return *this;

        const usize count = other._count;
        const void* src = other._data;
        Array::clear();
        memory_copy((void*)_data, _capacity, src, count);
        _count = count;
        return *this;
    }
    bool StrBuilder::operator==(const StrBuilder& other) noexcept
    {
        if (_count != other._count) return false;
        return memory_equals((void*)_data, _count, (void*)other._data, other._count);
    }
    u64 StrBuilder::hash(u64 seed, const StrBuilder& key, Hasher_fn callback)
    {
        if (!callback) { ASSERT(callback, "Hasher function could not be null"); return 0; }
        if (key.data() == nullptr || key.count() == 0) return callback(seed, "", 0);
        return callback(seed, key.data(), key.count());
    }

    void assert_default_(bool condition, const char* file_name, int line, const char* text) noexcept
    {
    #if SL_ENABLE_ASSERT == 1
        if (!condition)
        {
            fprintf(stderr, "%s:%d: [ASSERT] %s\n", file_name, line, text);
            DEBUG_BREAK();
            exit(1);
        }
    #else
        (void)condition; (void)file_name; (void)line; (void)text;
    #endif // SL_ENABLE_ASSERT == 1
    }

    void assert_debug_(bool condition, const char* file_name, int line, const char* text) noexcept
    {
    #if defined(_DEBUG) && SL_ENABLE_ASSERT == 1
        if (!condition)
        {
            fprintf(stderr, "%s:%d: [ASSERT] %s\n", file_name, line, text);
            DEBUG_BREAK();
        }
    #else
        (void)(condition); (void)(file_name); (void)(line); (void)(text);
    #endif // _DEBUG && SL_ENABLE_ASSERT == 1
    }

    bool memory_equals(const void* ptr1, usize ptr1_size, const void* ptr2, usize ptr2_size) noexcept
    {
        return memory_compare(ptr1, ptr1_size, ptr2, ptr2_size) == 0;
    }

    ptrdiff_t memory_compare(const void* ptr1, usize ptr1_size, const void* ptr2, usize ptr2_size) noexcept
    {
        if (ptr1_size == 0 && ptr2_size == 0) return 0;
        if (ptr1 == nullptr && ptr2 == nullptr) return 0;
        if (ptr1 == nullptr) return -1;
        if (ptr2 == nullptr) return 1;

        const usize min_size = std::min(ptr1_size, ptr2_size);
        if (min_size > 0) {
            const int cmp = memcmp(ptr1, ptr2, min_size);
            if (cmp != 0) return (ptrdiff_t)cmp;
        }

        if (ptr1_size == ptr2_size) return 0;
        return ptr1_size < ptr2_size ? -1 : 1;
    }

    void memory_copy(void* dest, usize dest_size, const void* src, usize src_size) noexcept
    {
        ASSERT_NOT_NULL(src);
        ASSERT_NOT_NULL(dest);
        if (src == nullptr || dest == nullptr) return;

        const usize copy_size = std::min(dest_size, src_size);
        memmove(dest, src, copy_size);
    }

    void memory_zero(void* src, usize size) noexcept
    {
        memory_set(src, 0, size);
    }

    void memory_set(void* src, u8 data, usize size) noexcept
    {
        ASSERT_NOT_NULL(src);
        if (src == nullptr) return;

        memset(src, data, size);
    }

    usize memory_strlen(const char* ptr) noexcept
    {
        return ptr ? strlen(ptr) : 0;
    }

    usize memory_wstrlen(const wchar_t* ptr_) noexcept
    {
        const char* ptr = (const char*) ptr_;
        if (ptr == nullptr) return 0;

        usize len = 0;
        while (true) {
            bool is_null = true;
            for (usize i = 0; i < sizeof(wchar_t); ++i)
            {
                if (ptr[len + i] != '\0') {
                    is_null = false;
                    break;
                }
            }
            if (is_null) break;
            len += sizeof(wchar_t);
        }
        return len;
    }

    void* memory_format(Allocator& allocator, usize& size_out, const char* format, va_list args) noexcept
    {
        size_out = 0;
        if (format == nullptr) return nullptr;

        va_list args_copy;
        va_copy(args_copy, args);
        const int needed = vsnprintf(nullptr, 0, format, args_copy);
        va_end(args_copy);
        if (needed < 0) return nullptr;

        // Always allocate at least one byte so the result is a valid C string.
        const usize buffer_size = (usize)needed + 1;
        char* ptr = (char*)allocator.allocate(buffer_size);
        if (ptr == nullptr) return nullptr;

        va_copy(args_copy, args);
        const int written = vsnprintf(ptr, buffer_size, format, args_copy);
        va_end(args_copy);
        if (written < 0) {
            ptr[0] = '\0';
            return ptr;
        }

        size_out = (usize)written;
        return ptr;
    }

    void* memory_format(Allocator& allocator, usize& size_out, const char* format, ...) noexcept
    {
        va_list args;
        va_start(args, format);
            void* ptr = memory_format(allocator, size_out, format, args);
        va_end(args);
        return ptr;
    }

    void* memory_duplicate(Allocator& allocator, const void* ptr, usize size) noexcept
    {
        if (ptr == nullptr) return nullptr;

        void* new_ptr = allocator.allocate(size + 1);
        if (new_ptr == nullptr) return nullptr;
        memory_copy(new_ptr, size, ptr, size);
        ((char*)new_ptr)[size] = '\0';
        return new_ptr;
    }

    void* memory_duplicate(Allocator& allocator, const void* ptr) noexcept
    {
        if (ptr == nullptr) return nullptr;
        return memory_duplicate(allocator, ptr, memory_strlen((const char*)ptr));
    }

    void log_set_min_level(LogLevel level)
    {
        logger_min_level = level;
    }

    LogLevel log_get_min_level()
    {
        return logger_min_level;
    }

    bool log_level_enabled(LogLevel level)
    {
        return level >= logger_min_level;
    }

    void log_va(LogLevel level, const char* const format, va_list args)
    {
        if (level < logger_min_level) return;
        logger_handler(level, format, args);
    }

    void log_level(LogLevel level, const char* const format, ...)
    {
        va_list args;
        va_start(args, format);
        log_va(level, format, args);
        va_end(args);
    }

    void log_set_current(Logger_handler log)
    {
        logger_handler = log;
    }

    Logger_handler log_get_current()
    {
        return logger_handler;
    }

    void logger_default(LogLevel level, const char* const format, va_list args)
    {
        switch (level)
        {
            case LOG_TRACE:
                fprintf(stdout, "[TRACE] ");
                break;
            case LOG_INFO:
                fprintf(stdout, "[INFO] ");
                break;
            case LOG_WARNING:
                fprintf(stdout, "[WARNING] ");
                break;
            case LOG_ERROR:
                fprintf(stdout, "[ERROR] ");
                break;
            case LOG_EMPTY: break;
            case LOG_DISABLE: return;
            default: UNREACHABLE("logger_default");
        }
        vfprintf(stdout, format, args);
    }

    void logger_colored(LogLevel level, const char* const format, va_list args)
    {
        switch (level)
        {
            case LOG_TRACE:
                fprintf(stdout, "\x1b[36m[TRACE] ");
                break;
            case LOG_INFO:
                fprintf(stdout, "\x1b[94m[INFO] ");
                break;
            case LOG_WARNING:
                fprintf(stdout, "\x1b[33m[WARNING] ");
                break;
            case LOG_ERROR:
                fprintf(stdout, "\x1b[31m[ERROR] ");
                break;
            case LOG_EMPTY: break;
            case LOG_DISABLE: return;
            default: UNREACHABLE("logger_colored");
        }

        vfprintf(stdout, format, args);
        printf("\x1b[0m");
    }

    void logger_muted(LogLevel level, const char* const format, va_list args)
    {
        UNUSED(level);
        UNUSED(format);
        UNUSED(args);
    }

    void log(const char* const format, ...)
    {
        va_list args;
        va_start(args, format);
        log_va(LOG_EMPTY, format, args);
        va_end(args);
    }
    void log_trace(const char* const format, ...)
    {
        va_list args;
        va_start(args, format);
        log_va(LOG_TRACE, format, args);
        va_end(args);
    }
    void log_info(const char* const format, ...)
    {
        va_list args;
        va_start(args, format);
        log_va(LOG_INFO, format, args);
        va_end(args);
    }
    void log_warning(const char* const format, ...)
    {
        va_list args;
        va_start(args, format);
        log_va(LOG_WARNING, format, args);
        va_end(args);
    }
    void log_error(const char* const format, ...)
    {
        va_list args;
        va_start(args, format);
        log_va(LOG_ERROR, format, args);
        va_end(args);
    }

    StrView::StrView(const char* str, usize size)
        : data(str), size(size)
    {
    }

    StrView::StrView(const char* str)
        : data(str), size(0)
    {
        ASSERT_NOT_NULL(str);
        this->size = memory_strlen(str);
    }

    StrView::StrView()
        : data(nullptr), size(0)
    {
    }

    bool StrView::operator==(const StrView& right) const noexcept
    {
        return equals(right);
    }

    bool StrView::operator!=(const StrView& right) const noexcept
    {
        return !equals(right);
    }

    usize StrView::find_first(char ch) const noexcept
    {
        if (data == nullptr || size == 0) return INVALID_INDEX;

        const void* found = memchr(data, static_cast<int>(static_cast<unsigned char>(ch)), size);
        if (found == nullptr) return INVALID_INDEX;

        return static_cast<usize>(static_cast<const char*>(found) - data);
    }

    usize StrView::find_first_until(char ch, char until) const noexcept
    {
        for (usize i = 0; i < size; ++i) {
            if (data[i] == ch) return i;
            if (data[i] == until) break;
        }
        return INVALID_INDEX;
    }

    usize StrView::find_last(char ch) const noexcept
    {
        if (data == nullptr || size == 0) return INVALID_INDEX;

        for (usize i = size; i > 0; --i) {
            if (data[i - 1] == ch)
                return i - 1;
        }

        return INVALID_INDEX;
    }

    usize StrView::find_last_until(char ch, char until) const noexcept
    {
        usize index = INVALID_INDEX;
        for (usize i = 0; i < size; ++i) {
            if (this->data[i] == until)
                break;
            if (this->data[i] == ch)
                index = i;
        }
        return index;
    }

    bool StrView::split_by_char(LocalArray<StrView>& array_out, char character) const noexcept
    {
        array_out.clear();
        usize start = 0;

        for (usize i = 0; i <= size; ++i) {
            if (i == size || data[i] == character) {
                if (i > start) {
                    array_out.push(StrView{data + start, i - start});
                }
                start = i + 1;
            }
        }

        return array_out.count() > 0;
    }


    static usize sv_find_first_match(StrView self, StrView word) noexcept
    {
        if (word.size == 0 || word.size > self.size)
            return StrView::INVALID_INDEX;
        if (self.data == nullptr || word.data == nullptr)
            return StrView::INVALID_INDEX;

        const usize limit = self.size - word.size + 1;
        const unsigned char first = static_cast<unsigned char>(word.data[0]);

        for (usize i = 0; i < limit;) {
            const void* found = memchr(self.data + i, static_cast<int>(first), limit - i);
            if (found == nullptr)
                return StrView::INVALID_INDEX;

            const usize pos = static_cast<usize>(static_cast<const char*>(found) - self.data);
            if (word.size == 1 || memcmp(static_cast<const char*>(found) + 1, word.data + 1, word.size - 1) == 0)
                return pos;

            i = pos + 1;
        }

        return StrView::INVALID_INDEX;
    }

    usize StrView::find_first(StrView word) const noexcept
    {
        return sv_find_first_match(*this, word);
    }

    usize StrView::find_last(StrView word) const noexcept
    {
        usize latest_match = INVALID_INDEX;
        for (usize pos = sv_find_first_match(*this, word); pos != INVALID_INDEX; pos = sv_find_first_match({data + pos + 1, size - pos - 1}, word)) {
            latest_match = pos;
        }

        return latest_match;
    }

    usize StrView::find_first_of_chars(StrView chars) const noexcept
    {
        if (chars.data == nullptr || data == nullptr)
            return INVALID_INDEX;

        for (usize i = 0; i < size; ++i) {
            for (usize j = 0; j < chars.size; ++j) {
                if (data[i] == chars.data[j]) {
                    return i;
                }
            }
        }
        return INVALID_INDEX;
    }

    usize StrView::find_last_of_chars(StrView chars) const noexcept
    {
        if (chars.data == nullptr || data == nullptr)
            return INVALID_INDEX;

        if (chars.size == 1)
            return find_last(chars.data[0]);

        for (usize i = size; i > 0; --i) {
            for (usize j = 0; j < chars.size; ++j) {
                if (data[i - 1] == chars.data[j]) {
                    return i - 1;
                }
            }
        }
        return INVALID_INDEX;
    }

    bool StrView::starts_with(StrView prefix) const noexcept
    {
        if (prefix.size > size)
            return false;

        return memory_equals(data, prefix.size, prefix.data, prefix.size);
    }

    bool StrView::ends_with(StrView suffix) const noexcept
    {
        if (suffix.size > size)
            return false;

        const usize offset_size = (size - suffix.size);
        return memory_equals(data + offset_size, size - offset_size, suffix.data, suffix.size);
    }

    bool StrView::contains(char ch) const noexcept
    {
        return find_first(ch) != INVALID_INDEX;
    }

    bool StrView::contains(StrView word) const noexcept
    {
        return find_first(word) != INVALID_INDEX;
    }

    usize StrView::trim_left_char(char ch) noexcept
    {
        usize trimed_count = 0;
        while (size > 0 && *data == ch)
        {
            ++trimed_count;
            ++data;
            --size;
        }
        return trimed_count;
    }

    usize StrView::trim_right_char(char ch) noexcept
    {
        usize trimed_count = 0;
        while (size > 0 && *(data + size - 1) == ch) {
            ++trimed_count;
            --size;
        }
        return trimed_count;
    }

    usize StrView::trim_left() noexcept
    {
        return trim_left_char(' ');
    }

    usize StrView::trim_right() noexcept
    {
        return trim_right_char(' ');
    }

    usize StrView::trim() noexcept
    {
        usize total = 0;
        total += trim_left();
        total += trim_right();
        return total;
    }

    s32 StrView::compare(StrView sv) const noexcept
    {
        return (s32)memory_compare(data, size, sv.data, sv.size);
    }

    bool StrView::equals(StrView sv) const noexcept
    {
        if (size != sv.size) return false;
        return memory_equals(data, size, sv.data, sv.size);
    }

    usize StrView::at(usize index) const noexcept
    {
        if (index >= size)
            return INVALID_INDEX;
        return static_cast<usize>(static_cast<u8>(*(data + index)));
    }

    StrView StrView::sub_view(usize start_index, usize end_index)
    {
        ASSERT_TRUE(start_index <= end_index && end_index <= size);
        StrView sub{data + start_index, end_index - start_index};
        return sub;
    }

    StrView StrView::chop_left(usize count) noexcept
    {
        if (count > size) { ASSERT_TRUE(size >= count); count = size; }
        StrView chopped{data, count};
        data += count;
        size -= count;
        return chopped;
    }

    StrView StrView::chop_right(usize count) noexcept
    {
        if (count > size) { ASSERT_TRUE(size >= count); count = size; }
        StrView chopped{data + (size - count), count};
        size -= count;
        return chopped;
    }

    StrView StrView::chop_left_by_delimeter(StrView delim) noexcept
    {
        ASSERT_TRUE(!delim.is_empty());

        usize pos = find_first(delim);
        if (pos == INVALID_INDEX) {
            StrView copy = *this;
            data = nullptr;
            size = 0;
            return copy;
        }

        StrView chopped{data, pos + delim.size};
        data += pos + delim.size;
        size -= pos + delim.size;
        return chopped;
    }

    StrView StrView::chop_right_by_delimeter(StrView delim) noexcept
    {
        ASSERT_TRUE(!delim.is_empty());

        usize pos = find_last(delim);
        if (pos == INVALID_INDEX) {
            StrView copy = *this;
            data = nullptr;
            size = 0;
            return copy;
        }

        StrView chopped{data + pos, size - pos};
        size = pos;
        return chopped;
    }

    bool StrView::is_empty() const noexcept
    {
        return size < 1;
    }

    bool StrView::is_valid_index(usize index) const noexcept
    {
        return index < size;
    }

    char StrView::first() const noexcept
    {
        if (size < 1) return '\0';
        return data[0];
    }

    char StrView::last() const noexcept
    {
        if (size < 1) return '\0';
        return data[size - 1];
    }

    bool StrView::contains_non_ascii_char() const noexcept
    {
        if (data == nullptr || size == 0) return false;

        for (usize i = 0; i < size; ++i) {
            if (static_cast<u8>(data[i]) > 0x7F)
                return true;
        }
        return false;
    }

    u64 StrView::hash(u64 seed, const StrView& key, Hasher_fn callback)
    {
        if (!callback) { ASSERT(callback, "Hasher function could not be null"); return 0; }
        if (key.data == nullptr || key.size == 0) return callback(seed, "", 0);
        return callback(seed, key.data, key.size);
    }

    u64 hasher_fn_default(u64 seed, const void* key, usize key_len)
    {
        const u64 prime = 1099511628211ull;
        u64 hash = 14695981039346656037ull;

        hash ^= seed;
        hash *= prime;

        if (key != nullptr) {
            auto* bytes = (const u8*)key;
            for (usize i = 0; i < key_len; ++i) {
                hash ^= (u64)bytes[i];
                hash *= prime;
            }
        }

        return hash;
    }
} // namespace Sl
#endif // !SL_IMPLEMENTATION

#endif // !SL_CORE_H
