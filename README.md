# archm64
 
Arch-M64 is a custom virtual cpu with own architecture.

Current Version: Beta 0.1

Status: InDev


## Compiling

requirements: g++/clang++, make

#### ArchLinux:
```
yay -S clang++ make
```

then 

```
git clone https://github.com/Naharashu/archm64.git
cd archm64
make
```


## Scripts

Installing archm64 on termux

```
./termux.sh 
```

Installing archm64 on linux


```
./install.sh
```

Test vm:

```
./examples.sh
```


## Preprocesor directives

`#include [filename]` - include file's code

`#extern [lable nams]` - declare label as extern(for linker only)

`#define [NAME] (value)` - defines NAME, value is optional

`#undef [NAME]` - undefined NAME

`#ifdef [NAME]` - if NAME is defined

`#ifndef [NAME]` - if NAME is not defined

`#ifeq [NAME] [NAME2]` - if NAME value equal to NAME2

`#ifneq [NAME] [NAME2]` - if NAME value not equal to NAME2

`#else` - else statement for preprocessor

`#endif` - reqiured to end if statements in preprocessor
