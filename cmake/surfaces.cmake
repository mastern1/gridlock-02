# Lists the pictures in assets/surfaces in one C++ file; the assembler puts them into the program as they are, so it needs no files beside it.
# Run by CMakeLists.txt: cmake -DOUT=<file.cpp> -DDIR=<assets/surfaces> -P surfaces.cmake
file(GLOB pics ${DIR}/*.jpg)
list(SORT pics)
set(body "")
set(table "")
set(count 0)
foreach(f IN LISTS pics)
  string(APPEND body "asm(\".section .rodata\\n.balign 16\\nsurface${count}:\\n.incbin \\\"${f}\\\"\\nsurface${count}_end:\\n.previous\\n\");\nextern \"C\" const unsigned char surface${count}[], surface${count}_end[];\n")
  string(APPEND table "    {surface${count}, surface${count}_end},\n")
  math(EXPR count "${count} + 1")
endforeach()
file(WRITE ${OUT} "// Made by cmake/surfaces.cmake from assets/surfaces. Do not edit.
struct SurfaceFile {
  const unsigned char *data, *end;
};
extern const SurfaceFile SURFACE_FILES[];
extern const int SURFACE_FILE_N;
${body}const SurfaceFile SURFACE_FILES[] = {
${table}};
const int SURFACE_FILE_N = ${count};
")
