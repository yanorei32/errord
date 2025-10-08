errord.exe: src/main.c
	i686-w64-mingw32-gcc src/main.c -lWs2_32 -Wextra -o errord.exe

.PHONY: clean
clean:
	rm errord.exe
