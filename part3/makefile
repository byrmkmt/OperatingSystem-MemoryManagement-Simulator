all: project

project: sortArrays.o
	gcc -o sortArrays sortArrays.o -lm -lpthread

sortArrays.o: sortArrays.c
	gcc -c sortArrays.c

clean:
	rm *.o sortArrays
