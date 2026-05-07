run: build
	./result

build: clean
	gcc -c lib.c -o zinchukTUI.o
	gcc zinchukTUI.o main.c -o result -lm -lncurses

clean:
	rm -rfv zinchukTUI.o result

.PHONY: run

