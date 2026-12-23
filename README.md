# Huffman File Compressor

A command-line file compressor and decompressor written in C++, using Huffman coding.
The Huffman tree is built with our own `TreeNode` structure and a min-heap (`Heap`), without the standard priority queue.

## Branches

| Branch | What it contains |
|---|---|
| `main` | The complete project **up to the command-line interface (CLI) feature**. Single-pass Huffman compression and decompression. |
| `feature-recurssion` | Everything in `main`, plus **automatic recursive compression** (up to 5 rounds). This feature is **not** in `main`. |

The two branches use different `.cod` file formats, so a file compressed on one branch cannot be decompressed with the other.

## Features (main branch)

- Builds a frequency table for every byte of the input file (any file type, not only text) and saves it to `frequency.txt`.
- Builds a Huffman tree and walks it to generate a binary code for each byte.
- Encodes the file into a `.com` file, packing the bits 8 per byte. The last incomplete byte is padded with `0` bits.
- Saves the codes and the padding length in a `.cod` file, so a file can be decompressed later **without the original file**.
- Decompresses a `.com` file with its `.cod` file and restores the original file name and contents.
- Handles empty files and files with only one unique character.
- The compressed file is never larger than the original.
- Command-line interface with `-c` and `-d`, or a simple menu when started with no arguments.

## Build

The project is written in C++ and needs no external libraries, so any C++ compiler can build it.

Visual Studio: create a C++ console project, add the source file, and build.

Command line (for example with the g++ or clang++ compiler):

```
g++ -o HuffmanTree main.cpp
```

## Usage

### Command line

Compress a file. This creates `inputfile.com` and `inputfile.cod` in the same folder as the input file:

```
HuffmanTree.exe -c inputfile
```

Decompress. Give the `.com` file; its `.cod` file must be in the same folder. The original file is created in that folder:

```
HuffmanTree.exe -d filename.com
```

Put paths that contain spaces in quotes: `HuffmanTree.exe -c "C:\My Files\notes.txt"`.

If the original file already exists, the program asks before overwriting it.

### Menu

Run the program without arguments and choose `1) Compress` or `2) Decompress`, then enter the file path.

### Example

```
HuffmanTree.exe -c document.txt
    -> document.txt.com   (compressed data)
    -> document.txt.cod   (codes needed to decompress)

HuffmanTree.exe -d document.txt.com
    -> document.txt       (identical to the original)
```

## File formats

**`.com`** is the compressed data: the Huffman code of every input byte, packed 8 bits per byte. The unused bits of the last byte are `0`.

**`.cod`** is plain text:

```
<padding bits in the last byte of the .com file>
<ASCII number> <binary code>
<ASCII number> <binary code>
...
```

## How it works

1. **Count** how often each byte occurs in the input file.
2. **Build the tree.** Every byte becomes a leaf in a min-heap. The two smallest nodes are repeatedly merged into a parent until one node (the root) remains.
3. **Generate the codes.** Going left adds `0`, going right adds `1`. The path to a leaf is the code of that byte.
4. **Encode.** Replace every byte by its code and write the bits to the `.com` file.
5. **Decompress.** Rebuild the tree from the `.cod` file, read the `.com` bits one by one, walk the tree until a leaf is reached, write that byte, and start again from the root. The padding bits at the end are ignored.

## Recursive compression (separate branch)

Available only on the `feature-recurssion` branch. After the first compression, the program automatically compresses the result again:

- At most **5 rounds** in total.
- Round 1 is always kept. Each later round is kept only if its output is **smaller**; otherwise the process stops.
- The `.cod` file stores the number of rounds and the code table of every round.
- Decompression reads the number of rounds from the `.cod` file and reverses all rounds automatically, last one first.

Usage is the same as on `main`. Each extra round adds its own code table to the `.cod` file, so many rounds can make the `.cod` file large.

## Notes

- `frequency.txt` is written to the folder the program is run from.
- Random or already compressed data usually cannot be compressed further; the `.com` file will then be about the same size as the original.
- Do not rename the `.com` and `.cod` files separately. Decompression looks for the `.cod` file that has the same name as the `.com` file.
