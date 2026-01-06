#include "loader.h"

Elf32_Ehdr *ehdr;
Elf32_Phdr *phdr;
int fd;

/*
 * release memory and other cleanups
 */
/*
 * Release memory and other cleanups
 */
void loader_cleanup() {
    if (phdr) {
        free(phdr);
        phdr = NULL;
    }
    if (ehdr) {
        free(ehdr);
        ehdr = NULL;
    }
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }

}

// Error handler
static void ErrorHandler(const char *msg) {
    perror(msg);
    loader_cleanup();
    exit(1);
}
/*
 * Load and run the ELF executable file
 */
void load_and_run_elf(char** exe) {
  int fd = open(exe[0], O_RDONLY);
  if (fd < 0){
        ErrorHandler("ELF file not opened");
    }

  // 1. Load entire binary content into the memory from the ELF file.
  //Reading from ELF header
  Elf32_Ehdr *elf_header = malloc(sizeof(Elf32_Ehdr));
  if (elf_header == NULL) {
    ErrorHandler("ELF header allocation failed");
  }


  ssize_t elf_hdr_bytes = read(fd, elf_header, sizeof(Elf32_Ehdr));
  if (elf_hdr_bytes != sizeof(Elf32_Ehdr)) {
      ErrorHandler("failed to read ELF header");
  }
  
  // 2. Iterate through the PHDR table and find the section of PT_LOAD 
  //    type that contains the address of the entrypoint method in fib.c
  size_t phdr_count = elf_header->e_phnum;
  size_t phdr_size = sizeof(Elf32_Phdr) * phdr_count;

  Elf32_Phdr *prog_headers = malloc(phdr_size);

  if (!prog_headers){
    ErrorHandler("program header table not found");
  }

  if (lseek(fd, elf_header->e_phoff, SEEK_SET) < 0){
    ErrorHandler("failed to seek to program headers");
  }

  ssize_t phdr_bytes = read(fd, prog_headers, phdr_size);

  Elf32_Phdr *entry_segment = NULL;

    for (int i = 0; i < phdr_count; i++) {
        if (prog_headers[i].p_type != PT_LOAD) {
            continue;
        }

        Elf32_Addr seg_start = prog_headers[i].p_vaddr;
        Elf32_Addr seg_end   = prog_headers[i].p_vaddr + prog_headers[i].p_memsz;

        if (elf_header->e_entry >= seg_start && elf_header->e_entry < seg_end) {
            entry_segment = &prog_headers[i];
            break;
        }
    }
  
  
  
  // 3. Allocate memory of the size "p_memsz" using mmap function 
  //    and then copy the segment content
    size_t mem_size = entry_segment->p_memsz;

    char *segment_mem = mmap(NULL, mem_size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, 0, 0);
    if (lseek(fd, entry_segment->p_offset, SEEK_SET) < 0){
        ErrorHandler("failed to seek to segment data");
    }

    size_t file_size = entry_segment->p_filesz;
    ssize_t read_bytes = read(fd, segment_mem, file_size);
    if (read_bytes != file_size) {
      ErrorHandler("failed to read segment data");
    }

  // 4. Navigate to the entrypoint address into the segment loaded in the memory in above step
    uintptr_t entry_offset = elf_header->e_entry - entry_segment->p_vaddr;
    char *entry_addr = segment_mem + entry_offset;
  // 5. Typecast the address to that of function pointer matching "_start" method in fib.c.
    int (*_start)() = (int (*)()) entry_addr;
  // 6. Call the "_start" method and print the value returned from the "_start"
  int result = _start();
  printf("User _start return value = %d\n",result);
}

int main(int argc, char** argv) 
{
  if(argc != 2) {
    printf("Usage: %s <ELF Executable> \n",argv[0]);
    exit(1);
  }
  // 1. carry out necessary checks on the input ELF file
  // 2. passing it to the loader for carrying out the loading/execution
  load_and_run_elf(&argv[1]);
  // 3. invoke the cleanup routine inside the loader  
  loader_cleanup();
  return 0;
}
