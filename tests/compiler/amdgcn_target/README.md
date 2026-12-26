# tests/compiler/amdgcn_target

- `test_amdgcn_target.cpp`: the architectures the target answers to, generic ones among them.
- `test_amdgcn_compiler.cpp`: the options of the front end's pass, the lines of AMD's compiler and
  linker, and the search for kernels in an ELF file the test writes field by field. The runner starts
  nothing and the files are in memory.
