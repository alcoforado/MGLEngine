#include <vector>

template <typename Signature, std::size_t Capacity = 64>
class InlineTask;

template <typename R, typename... Args, std::size_t Capacity>
class InlineTask<R(Args...), Capacity> {
    // 1. Custom VTable for type-erased operations
    struct VTable {
        R(*invoke)(void* storage, Args&&... args);
        void (*move)(void* dst, void* src) noexcept;
        void (*destroy)(void* storage) noexcept;
    };

    template <typename F>
    static constexpr VTable vtable_for = {
        // Invoke
        [](void* storage, Args&&... args) -> R {
            return (*std::launder(static_cast<F*>(storage)))(std::forward<Args>(args)...);
        },
        // Move into new inline buffer (for std::vector reallocations)
        [](void* dst, void* src) noexcept {
            F* src_fn = std::launder(static_cast<F*>(src));
            ::new (dst) F(std::move(*src_fn));
            src_fn->~F();
        },
        // Destroy
        [](void* storage) noexcept {
            std::launder(static_cast<F*>(storage))->~F();
        }
    };

    alignas(std::max_align_t) std::byte buffer_[Capacity];
    const VTable* vtable_ = nullptr;

public:
    InlineTask() = default;

    // Construct from any callable that fits within Capacity
    template <typename F, typename Decayed = std::decay_t<F>,
        typename = std::enable_if_t<!std::is_same_v<Decayed, InlineTask>>>
    InlineTask(F&& f) {
        static_assert(sizeof(Decayed) <= Capacity,
            "Lambda capture exceeds InlineTask buffer capacity!");
        static_assert(alignof(Decayed) <= alignof(std::max_align_t),
            "Lambda alignment exceeds max_align_t!");
        static_assert(std::is_nothrow_move_constructible_v<Decayed>,
            "Captured objects must be nothrow move-constructible!");
        static_assert(std::is_invocable_r_v<R, Decayed&, Args...>,
            "Callable signature does not match InlineTask!");

        ::new (static_cast<void*>(buffer_)) Decayed(std::forward<F>(f));
        vtable_ = &vtable_for<Decayed>;
    }

    // Move constructor (required for std::vector resizing)
    InlineTask(InlineTask&& other) noexcept : vtable_(other.vtable_) {
        if (vtable_) {
            vtable_->move(buffer_, other.buffer_);
            other.vtable_ = nullptr;
        }
    }

    // Move assignment
    InlineTask& operator=(InlineTask&& other) noexcept {
        if (this != &other) {
            reset();
            vtable_ = other.vtable_;
            if (vtable_) {
                vtable_->move(buffer_, other.buffer_);
                other.vtable_ = nullptr;
            }
        }
        return *this;
    }

    // Disable copy to keep it lightweight & support move-only captures
    InlineTask(const InlineTask&) = delete;
    InlineTask& operator=(const InlineTask&) = delete;

    ~InlineTask() { reset(); }

    void reset() noexcept {
        if (vtable_) {
            vtable_->destroy(buffer_);
            vtable_ = nullptr;
        }
    }

    explicit operator bool() const noexcept { return vtable_ != nullptr; }

    R operator()(Args... args) {
        return vtable_->invoke(buffer_, std::forward<Args>(args)...);
    }
};