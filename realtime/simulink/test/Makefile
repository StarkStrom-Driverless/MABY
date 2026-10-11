MDL := test

all:
	gcc -I. -Ibuild/$(MDL)_ert_rtw -I../../driver \
	    -I../drivers/output -I../../driver/output \
	    -I../drivers/input -I../../driver/input \
	    main.c \
	    driver/output/maby_output.c ../drivers/output/sl_maby_output.c \
	    driver/input/maby_input.c ../drivers/input/sl_maby_input.c \
	    build/$(MDL)_ert_rtw/*.c -o $(MDL) -lm

clean:
	rm -f $(MDL)

.PHONY: all clean
