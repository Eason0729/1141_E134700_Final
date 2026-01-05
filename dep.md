
## Cross compiling

### Install mingw tool chain

```bash
# install deps
apt update && apt install -y libglu1-mesa-dev freeglut3-dev mesa-common-dev mingw-w64 cmake build-essential git libjpeg-dev libglew-dev wget python3 python-is-python3
```

```bash
git clone https://github.com/freeglut/freeglut.git
cd freeglut
mkdir cross-woe/ && cd cross-woe/
cmake \
  -D GNU_HOST=$GNU_HOST \
  -D CMAKE_TOOLCHAIN_FILE=../cmake/mingw_cross_toolchain.cmake \
  -D CMAKE_INSTALL_PREFIX=/fgwin \
  ..
make -j$(nproc)
make install DESTDIR=$HOME
```

```bash
git clone https://github.com/nigels-com/glew.git

cd glew
cd auto
make
cd ..

make SYSTEM=linux-mingw64
make SYSTEM=linux-mingw64 install.all
```

```bash
wget http://www.ijg.org/files/jpegsrc.v9.tar.gz
tar zxvf jpegsrc.v9.tar.gz
cd jpeg-9

make distclean 2>/dev/null || true

export CROSS=x86_64-w64-mingw32
export CC=${CROSS}-gcc
export CXX=${CROSS}-g++
export AR=${CROSS}-ar
export RANLIB=${CROSS}-ranlib
export STRIP=${CROSS}-strip

./configure \
    --host=${CROSS} \
    --build=$(gcc -dumpmachine) \
    --prefix=$HOME/mingw-jpeg \
    --enable-shared \
    --enable-static

make -j$(nproc)
make install
```
