game21: *.c *.h
	cc *.c -o game21

run: game21
	./game21

clean:
	rm -f game21