# Yalda DB

**Yalda DB** is a small educational database engine written in C++.

The project aims to help students understand how database systems work internally through a simple, hands-on implementation.

## Current Features

- Binary file storage
- Page-based storage architecture
- INTEGER, BIGINT, DOUBLE and STRING data types
- Insert, update and delete records
- Local HTTP server
- HTML-based management interface

## Project Structure

- `engine/` — C++ database engine
- `ui/` — HTML management interface
- `data/` — Database storage files
- `docs/` — Documentation

## Requirements

- C++17
- CMake 3.20+
- Windows (initial development platform)
- Microsoft Visual C++ Build Tools

## Build

From the project root:

```bash
cmake -S engine -B build
cmake --build build --config Release
```

Run the generated executable and open the HTML interface.

The local server address is:

`http://127.0.0.1:8080`

## Roadmap

- [ ] Improve storage reliability
- [ ] Add database schema support
- [ ] Implement indexing
- [ ] Implement query processing
- [ ] Add Linux support
- [ ] Improve the management interface
- [ ] Add educational documentation

## License

To be determined.
