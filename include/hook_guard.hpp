#ifndef HOOK_GUARD_HPP
#define HOOK_GUARD_HPP

static thread_local bool inside_hook = false;

class HookGuard {
      public:
        const bool reentered;

        HookGuard() : reentered(inside_hook) { inside_hook = true; }

        ~HookGuard() {
                if (!reentered)
                        inside_hook = false;
        }
};

#endif
