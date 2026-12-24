# Turns the typefaces in assets/fonts into one C++ file, so that the program needs no files beside it.
# Run by CMakeLists.txt: cmake -DOUT=<file.cpp> -DDIR=<assets/fonts> -P fonts.cmake
file(GLOB fonts ${DIR}/*.ttf)
list(SORT fonts)
set(body "")
set(table "")
set(count 0)
foreach(f IN LISTS fonts)
  get_filename_component(name ${f} NAME_WE)
  file(READ ${f} hex HEX)
  string(LENGTH "${hex}" n)
  math(EXPR n "${n} / 2")
  string(REGEX REPLACE "(................................)" "\\1\n" hex "${hex}")
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," hex "${hex}")
  string(APPEND body "static const unsigned char F${count}[] = {\n${hex}};\n")
  string(APPEND table "    {\"${name}\", F${count}, ${n}},\n")
  math(EXPR count "${count} + 1")
endforeach()
file(WRITE ${OUT} "// Made by cmake/fonts.cmake from assets/fonts. Do not edit.
struct FontFile {
  const char *name;
  const unsigned char *data;
  unsigned size;
};
extern const FontFile FONT_FILES[];
extern const int FONT_FILE_N;
${body}const FontFile FONT_FILES[] = {
${table}};
const int FONT_FILE_N = ${count};
")
