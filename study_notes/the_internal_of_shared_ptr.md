# The Internal of std::shared_ptr and std::make_shared

> The code examples are made for a personal studying purpose, so these examples do not guarantee to operate properly in a production environment.
> Also, the codes may differ from an internal implementation of a real STL library.

Every time I'm writing c++ codes, I often use std::shared_ptr to manage a lifecycle and ownership of heap allocated objects.
However, I noticed that I just know little about std::shared_ptr. What I only know about std::shared_ptr is just using 
a reference counting and a control block to handle the objects (similar to the reference-counting mechanism used in `CPython`). 
Thus, this document explains and discovers how std::shared_ptr does internally work and why it does matter to the c++ programming. 

> This document will mainly discuss the difference between std::shared_ptr and std::make_shared in terms of the process
> of constructs and destructs.

Unlike Python or Java known as high-level abstract programming languages, 
C++ is known as a system-level programming language, allowing programmers to utilize direct memory management
and deterministic resource control.
This specific idiom in C++, called RAII (Resource Acquisition Is Initialization), binds the lifetime 
of a resource to the lifetime of an object, 
enabling deterministic resource management through constructors and destructors.


Whereas generally using `malloc()` and `free()` for dynamic heap allocation and deallocation in a C environment,
C++ provides smart pointers that handle dynamically allocated memory.

According to [a cpp reference website](https://en.cppreference.com/cpp/memory/shared_ptr), "std::shared_ptr is a smart pointer that retains shared ownership of an object through a pointer".
The object owned by a shared pointer is allocated when first declared (`std::make_shared` or construction of `std::shared_ptr`)
and destroyed when its reference count is `0`.


The abstract of `std::shared_ptr` can be expressed as a c++ class in below.
```c++
struct control_block {
    std::atomic<size_t> use_count{1};
    std::atomic<size_t> weak_count{1};
    
    virtual ~control_block() = default;
    // Call a destorctor of a managed object.
    virtual void destroy_object() = 0;
    virtual void delete_this() { delete this; }
};

template<typename T>
struct control_block_pointer : control_block {
    T* ptr;

    explicit control_block_pointer(T* p)
        : ptr(p) {}

    void destroy_object() noexcept override {
        delete ptr;
    }
};

template<typename T>
class shared_ptr {
    T* _ptr = nullptr;
    control_block* _cb = nullptr;
    
    // a helper function that decreases referene count and deallocates a resource. 
    void release() {
        if (!_cb)
            return;
        
        if (_cb->use_count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            _cb->destroy_object();
            
            if (_cb->weak_count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
                _cb->delete_this();
            }
        }
    }
public:
    explicit shared_ptr(T* ptr) : _ptr(ptr) {
        if (_ptr) _cb = new control_block_pointer<T>(ptr);
    }
    shared_ptr() = default;
    ~shared_ptr() { 
        release();
    }
};
```
> In order to manage reference counts with thread-safety, the counters of `control_block` are using atomic variables.
> But it could differ depending on a compiler or c++ version.

The member `_ptr` stores the object pointer, while `_cb` points to the control block responsible for managing shared ownership.
When a deconstructor of shared_ptr is called, it decreases its reference count, then if the count becomes `0`, 
it automatically frees `_ptr` and `_cb` by using polymorphic methods of `control_block`, `cb->delete_object()` and `cb->delete_this()`.



The thing in this implementation is what if each pointer variable is allocated in different memory addresses?
Imagine to directly call a construct of the shared_ptr.

```c++
// Usage Example
auto data = shared_ptr<int>(new int(42));
```
There are two allocations with a new operation, ```new int(42)``` for `_ptr`
, and ```new control_block_pointer<T>(ptr)``` in a constructor of `shared_ptr` for `_cb`.


Note that `_cb` and `_ptr` are possibly allocated within different memory areas since it receives an allocated pointer object as an argument.
Why don't we allocate memory for both `_cb` and `_ptr` in a single operation within the same memory area?
This idea is applied to `std::make_shared`.

```c++

template<typename T>
struct control_block_in_place : control_block {
    alignas(T) unsigned char storage[sizeof(T)];
    
    template<typename... Args>
    control_block_in_place(Args&&... args) {
        // By using placement new, it creates a new object in an internal allocated storage.
        ::new (static_cast<void*>(storage)) T(std::forward<Args>(args)...);
    }
    
    T* get_ptr() { return reinterpret_cast<T*>(storage); }
    
    void destroy_object() override {
        get_ptr()->~T();
    }
    
};

template<typename T>
class shared_ptr {
    ...
    // This friend allows a make_shared function to access its private member variables '_ptr' and '_cb'.
    template<typename U, typename ...Args>
    friend shared_ptr<U> make_shared(Args&&...);
};

template<typename T, typename ...Args>
shared_ptr<T> make_shared(Args&&... args) {
    auto* cb_in_place = new control_block_in_place<T>(std::forward<Args>(args)...);
    
    shared_ptr<T> sp;
    sp._ptr = cb_in_place->get_ptr();
    sp._cb = cb_in_place;
    return sp;
}
```

Note that the `make_shared` allocates a required memory area at once `new` operation and assigns into member variables of `shared_ptr`.
This is a one of reasons why `std::make_shared` is used, and why many C++ textbooks and communities recommend to use
`std::make_shared` instead of a construct of `std::shared_ptr`.


References

https://en.cppreference.com/cpp/memory/shared_ptr

https://www.geeksforgeeks.org/cpp/smart-pointers-cpp

https://eel.is/c++draft/util.smartptr.shared