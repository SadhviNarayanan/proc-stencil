# -fcommon: globals are defined in headers (needed on GCC >= 10)
# -fno-pie -no-pie -fno-stack-protector -z execstack: required by HW5 so the
#   binary can be loaded from the disk image and run inside our OS
FLAGS = -Wno-builtin-declaration-mismatch -g -O0 -fcommon -fPIC -fno-stack-protector -z execstack

string:
	mkdir -p bin && gcc $(FLAGS) -Iinclude -I. util/string.c -o bin/string.o -c

string_test: string input
	mkdir -p bin && gcc $(FLAGS) -Iinclude -I. bin/string.o bin/input.o test/string_test.c -o bin/string_test

exec:
	mkdir -p bin && gcc $(FLAGS) -Iinclude -I. src/exec.c -o bin/exec.o -c

input: string
	mkdir -p bin && gcc $(FLAGS) -Iinclude -I. src/input.c -o bin/input.o -c

shell: exec input
	mkdir -p bin && gcc $(FLAGS) -Iinclude -I. bin/string.o bin/exec.o bin/input.o test/shell.c -o bin/shell -shared

readfile: exec input
	mkdir -p bin && gcc $(FLAGS) -Iinclude -I. bin/string.o bin/exec.o bin/input.o test/readfile.c -o bin/readfile

clean:
	rm -rf bin/*
