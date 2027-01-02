#include "arch/syscalls.h"
#include "arch/scheduler.h"
#include "proc/elf.h"
#include "arch/kernel_types.h"

u64 sys_execve(u64 path, u64 argv, u64 envp, u64, u64, u64){
    file_t* f = open((char*) path, NULL);

    if(!IS_ERR(f)){
        // begin ELF parsing
        elf_image im;
        int err = readelf(f, &im, argv, envp);

        if(err != 0){
            ERROR("Could not allocate virtual memory for process.\n");
            // close(f);
            return err;
        }

        pcb_t* current = get_current();
        proc_virt_mem_t* vmem_to_free = current->vmem;
        current->vmem = im.vmem;
        switch_user_tlb(va_to_pa(im.vmem->ttbr));

        vmem_free(vmem_to_free);

        trap_frame_t* tf = BASE_TRAPFRAME(current->kernel_stack);
        tf->sp_el0 = im.userstack;
        tf->elr_el1 = im.entrypoint;
        tf->spsr_el1 = 0;

        // zero out the threadpointer and overwrite the sysreg so the runtime can populate it
        current->tp = 0;
        WRITE_SYSREG(tpidr_el0, current->tp);

        // memprofiler_result* res;
        // profile(&(memprofiler_cfg){ .pid = get_current()->pid }, NULL);
        
        return 0;
    }else{
        return PTR_ERR(f);
    }
}
