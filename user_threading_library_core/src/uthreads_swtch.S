#
# Context Switch for User-Level Threads
# void thread_switch(struct thread *old, struct thread *next);
#

# sp offset: 4 (tid) + 4 (state) + 2048(stack) = 2056
.equ THREAD_SP_OFFSET, 2056

.globl thread_switch
thread_switch:
    # Save BOTH arguments before modifying stack
    movl 4(%esp), %eax          # old thread -> eax
    movl 8(%esp), %edx          # next thread -> edx (BEFORE pushes!)
    
    # Save callee-saved registers on old thread's stack
    pushl %ebp
    pushl %ebx
    pushl %esi
    pushl %edi
    
    # Save old stack pointer
    movl %esp, THREAD_SP_OFFSET(%eax)
    
    # Load new stack pointer (use edx, not stack offset)
    movl THREAD_SP_OFFSET(%edx), %esp
    
    # Restore callee-saved registers from new thread's stack
    popl %edi
    popl %esi
    popl %ebx
    popl %ebp
    
    ret