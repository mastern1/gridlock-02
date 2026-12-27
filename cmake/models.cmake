# Turns the models in assets/models into one C++ file, so that the program needs no files beside it.
# Run by CMakeLists.txt: cmake -DOUT=<file.cpp> -DDIR=<assets/models> -P models.cmake
file(GLOB models ${DIR}/*.car ${DIR}/*.man)
list(SORT models)
set(body "")
set(table "")
set(count 0)
foreach(f IN LISTS models)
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
file(WRITE ${OUT} "// Made by cmake/models.cmake from assets/models. Do not edit.
struct ModelFile {
  const char *name;
  const unsigned char *data;
  unsigned size;
};
extern const ModelFile MODEL_FILES[];
extern const int MODEL_FILE_N;
${body}const ModelFile MODEL_FILES[] = {
${table}};
const int MODEL_FILE_N = ${count};
")
