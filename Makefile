TARGET = game21
PREFIX = $(HOME)/.local/bin


game21: *.c *.h
	cc *.c -o $(TARGET)

.PHONY: all make run clean install uninstall

install: $(TARGET)
	install ./$(TARGET) "$(PREFIX)"

run: $(TARGET)
	./$(TARGET)

uninstall: $(TARGET)
	rm -f "$(PREFIX)/$(TARGET)"

clean:
	rm -f game21
