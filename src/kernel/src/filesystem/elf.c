#include "filesystem/elf.h"
#include "system/entry.h"
#include "types/kernel_types.h"
#include "utils/utils.h"
#include "uabi/rpos/errno.h"

extern void do_user_things();
extern void switch_user_tlb(u64);

int readelf(file_t* file, elf_image* ret, u64 argv, u64 envp){
    proc_virt_mem_t* vmem = vmem_alloc(TRUE);
    if(!vmem) return -ENOMEM;

    u64 new_proc_l0 = vmem->ttbr;

    ext4_block* block = (ext4_block*) kmalloc(sizeof(ext4_block));
    read(file, block, sizeof(ext4_block));

    elf64_header* header = (elf64_header*) block->data;
    u32 magic = *(u32*) header->e_ident;

    // check magic
    if(magic != ELF_MAGIC){
        ERROR("File is not an ELF executable.\n");
        kfree(block);
        return -ENOEXEC;
    }

    DEBUG("ELF Header:\n");
    DEBUG("  Type: %d\n", header->e_type);
    DEBUG("  Machine: %d\n", header->e_machine);
    DEBUG("  Version: %d\n", header->e_version);
    DEBUG("  Entry point: 0x%x\n", header->e_entry);
    DEBUG("  Program header offset: %d\n", header->e_phoff);
    DEBUG("  Section header offset: %d\n", header->e_shoff);
    DEBUG("  Flags: 0x%x\n", header->e_flags);
    DEBUG("  ELF header size: %d\n", header->e_ehsize);
    DEBUG("  Program header entry size: %d\n", header->e_phentsize);
    DEBUG("  Program header entry count: %d\n", header->e_phnum);
    DEBUG("  Section header entry size: %d\n", header->e_shentsize);
    DEBUG("  Section header entry count: %d\n", header->e_shnum);
    DEBUG("  Section header string table index: %d\n", header->e_shstrndx);

    u32 section_header_count = header->e_shnum;
    u32 string_table_section_header = header->e_shstrndx;

    // need to keep the current TTBR in the register so that argv is still reachable
    u64 user_stack = ustack_alloc(vmem, argv);           // SP_EL0
    
    // switch to new user virtual memory, also flushes TLB
    switch_user_tlb(va_to_pa(new_proc_l0));

    elf64_program_header* program_header = UNSCALED_POINTER_ADD(header, header->e_phoff);

    // TODO: Need to convert program headers into vmas

    u64 start_brk = 0;

    for(int i = 0; i < header->e_phnum; i++){
        DEBUG("Program header %d:\n", i + 1);
        DEBUG("  Type: %d\n", program_header->p_type);
        DEBUG("  Flags: 0x%x\n", program_header->p_flags);
        DEBUG("  Offset: %d\n", program_header->p_offset);
        DEBUG("  Virtual address: 0x%x\n", program_header->p_vaddr);

        if(program_header->p_type != PT_LOAD){
            program_header++;
            continue;
        }

        start_brk = MAX(ALIGN_UP(program_header->p_vaddr + program_header->p_memsz, PAGE_SIZE), start_brk);

        // if the section requires allocation, then allocate it
        u64 flags = MAP_USER;
        if(program_header->p_flags & PF_R) flags |= MAP_READ;
        if(program_header->p_flags & PF_W) flags |= MAP_WRITE;
        if(program_header->p_flags & PF_X) flags |= MAP_EXEC;

        u64 phys_block;

        u64 top_align = ALIGN_UP(program_header->p_vaddr + program_header->p_memsz, PAGE_SIZE);
        u64 bot_align = ALIGN_DOWN(program_header->p_vaddr, PAGE_SIZE);
        u64 pages_to_read = (top_align - bot_align) / PAGE_SIZE;

        // allocate all singleton pages required by this section. Mark them RW so memory can be copied
       for(int j = 0; j < pages_to_read; j++){
            // allocate physical block to contain the data we wish to store
            phys_block = buddy_alloc(PAGE_SIZE);

            // check the allocation
            if(!phys_block){
                kfree(block);
                vmem_free(vmem);
                return -ENOMEM;
            }

            // zero the user page
            memset((void*) phys_block, 0, PAGE_SIZE);

            // map physical block into user memory page by page
            map((program_header->p_vaddr + (j * PAGE_SIZE)), va_to_pa(phys_block), 0, MAP_USER | MAP_READ | MAP_WRITE, new_proc_l0);
       }

        // TODO: bss clearing eventually

        // seek and read the segment of memory into the freshly allocated memory
        seek(file, program_header->p_offset, SEEK_SET);
        read(file, program_header->p_vaddr, program_header->p_filesz);

        // find the offset of the memory within the page we need to copy to
        u64 in_page_offset = program_header->p_vaddr % PAGE_SIZE;

        // update the mapping for the region with proper permissions
        u64 start_addr = ALIGN_DOWN(program_header->p_vaddr, PAGE_SIZE);
        u64 end_addr = ALIGN_UP((program_header->p_vaddr + program_header->p_memsz), PAGE_SIZE);

        flush_icache_range(program_header->p_vaddr, program_header->p_vaddr + program_header->p_filesz);    
        update_mapping(start_addr, end_addr, flags, new_proc_l0);

        program_header++;
    }

    ret->userstack = user_stack;          // SP_EL0
    ret->entrypoint = header->e_entry;                       // ELR_EL1

    // copy the brk value over to the PCB. Make sure on proc init start_brk and brk are the same
    // brk grows separately from start_brk based on heap allocation
    vmem->start_brk = start_brk;
    vmem->brk = start_brk;

    // set the virtual memory return value
    ret->vmem = vmem;

    // free the block we allocated to read the ELF data
    kfree(block);

    // return 0 on success
    return 0;
}