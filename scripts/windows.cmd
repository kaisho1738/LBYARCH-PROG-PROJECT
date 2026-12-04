mkdir ..\build
nasm -f win64 ..\imgCvtGrayFloatToInt.asm -o ..\build\imgCvtGrayFloatToInt.obj
gcc ..\main.c ..\build\imgCvtGrayFloatToInt.obj -o ..\build\grayscale_converter.exe -lm
..\build\grayscale_converter.exe
