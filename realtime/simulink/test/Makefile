MDL := test

all:
	gcc -I. -Ibuild/$(MDL)_ert_rtw -I../drivers/output -I../../driver/output \
	    main.c driver/output/maby_output.c ../drivers/output/sl_maby_output.c \
	    build/$(MDL)_ert_rtw/*.c -o $(MDL) -lm

clean:
	rm -f $(MDL)

.PHONY: all clean
