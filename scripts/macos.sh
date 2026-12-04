mkdir -p ../build
nasm -f macho64 ../imgCvtGrayFloatToInt.asm -o ../build/imgCvtGrayFloatToInt.o
clang -arch x86_64 ../main.c ../build/imgCvtGrayFloatToInt.o -o ../build/grayscale_converter
../build/grayscale_converter
