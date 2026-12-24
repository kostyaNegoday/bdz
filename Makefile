TARGET = game21
PREFIX = $(HOME)/.local/bin

.PHONY: start make run clean install uninstall

game21: *.c *.h
	cc *.c -o $(TARGET)

start: $(TARGET)
	cc *.c -o $(TARGET)
	./$(TARGET)


install: $(TARGET)
	install ./$(TARGET) "$(PREFIX)"

run: $(TARGET)
	./$(TARGET)

uninstall: $(TARGET)
	rm -f "$(PREFIX)/$(TARGET)"

clean:
	rm -f game21
