# gzip in C

A gzip implementation written from scratch in C, working from the specifications:

- [RFC 1951](https://www.rfc-editor.org/rfc/rfc1951): the DEFLATE compressed data format
- [RFC 1952](https://www.rfc-editor.org/rfc/rfc1952): the gzip file format that wraps it

This is a learning project. The goal is to understand how DEFLATE works by implementing every part of it by hand, without zlib or any other compression library.

## Status

Early development. Nothing is usable yet, and the roadmap below shows what is done.

## Roadmap

The decompressor comes first, because it can be tested against files produced by the standard `gzip` tool.

### Decompression

- [x] Gzip header and trailer parsing
- [ ] Bit reader
- [ ] Stored blocks
- [ ] Fixed Huffman blocks
- [ ] Dynamic Huffman blocks
- [ ] CRC32 and size verification

### Compression

- [ ] Gzip output using stored blocks
- [ ] Fixed Huffman coding
- [ ] LZ77 matching over a 32 KB window
- [ ] Dynamic Huffman coding

## How it works

DEFLATE combines two techniques:

1. **LZ77** replaces repeated data with references to an earlier copy, each stored as a length and a distance back.
2. **Huffman coding** then gives shorter bit sequences to the symbols that appear most often.

The result is a series of blocks, each either stored as is, compressed with a fixed Huffman table defined by the RFC, or compressed with a table built for that block. Gzip adds a header in front, then a CRC32 checksum and the original size at the end so the output can be verified.
