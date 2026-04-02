# Exercise 2: Count "Panda" In Wikipedia XML

This project counts how many times the substring `Panda` appears in
`enwiki-20231120-abstract1.xml`.

Performance-oriented choices:

- memory-mapped file access on Windows to avoid copying a 1 GB file
- multi-threaded scanning
- partitioning by start position, so no match is missed at chunk boundaries
- `memchr`-based search for `P`, then direct comparison with `Panda`
- timing scope includes opening the file, mapping the file, and counting
- benchmark thread count does not exceed the machine's physical CPU core count
- no warm-up pass is used before the timed comparison

Build:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Run from the project root:

```powershell
.\build\Release\exercise2_panda_count.exe ..\enwiki-20231120-abstract1.xml
```

Run from the repository root:

```powershell
.\exercise2_panda_count\build\Release\exercise2_panda_count.exe enwiki-20231120-abstract1.xml
```

Optional:

```powershell
.\build\Release\exercise2_panda_count.exe ..\enwiki-20231120-abstract1.xml 8
```

The second argument limits the maximum tested thread count, but it will still
not exceed the physical CPU core count of the machine.

Notes:

- The dataset file is not included in this repository.
- The program prints the total number of `Panda` matches and the first 20 match
  byte offsets.
- Windows OS file cache is not forcibly cleared between benchmark runs.
