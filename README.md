# Planetan: Program Editor
Tool to create planetarium-like video program

## Install
``` bash
# install tools
sudo apt install git make g++

# install dependency
sudo apt install libopencv-dev

# clone, build and install repository
git clone https://github.com/e-johnnis/PlanetanProgramEditor
cd PlanetanProgramEditor
make
sudo make install

# help will be shown if installed successfully
ppe -h
```

### Usage

For details about PPE file format, see [command reference](./PPC_REF.md) and [example](./example.ppc)

``` bash
# create a WebM video with default name
ppe example.ppc
```