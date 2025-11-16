# Distributed File System - Integration Guide

## Overview
This system consists of three main components:
- **Name Server**: Central coordinator (port 8080)
- **Storage Server**: File storage and operations
- **Client**: User interface for file operations

## Quick Start (Windows)

### 1. Build Everything
```cmd
build_all.bat
```

### 2. Run Demo (starts all components)
```cmd
run_demo.bat
```

### 3. Manual Start (for more control)

**Terminal 1 - Name Server:**
```cmd
cd name_server
bin\name_server.exe
```

**Terminal 2 - Storage Server:**
```cmd
cd storage_server
bin\storage_server.exe -n 8080 -c 9091 -s storage_data
```

**Terminal 3 - Client:**
```cmd
cd client_server
bin\client.exe
```

## System Architecture

```
┌──────────┐         ┌──────────────┐         ┌──────────────────┐
│  Client  │◄───────►│ Name Server  │◄───────►│ Storage Server   │
│          │         │  (port 8080) │         │  (port 9091)     │
└──────────┘         └──────────────┘         └──────────────────┘
     │                                                  ▲
     │                                                  │
     └──────────────────────────────────────────────────┘
              (Direct connection for file operations)
```

## How It Works

1. **Initialization**:
   - Name Server starts and listens on port 8080
   - Storage Server connects to Name Server and registers itself with its file list
   - Client connects to Name Server with username

2. **File Operations Flow**:
   - **CREATE/VIEW/LIST/INFO**: Client → Name Server (NS handles directly)
   - **READ/WRITE/STREAM/DELETE**: 
     - Client → Name Server (gets storage server address)
     - Client → Storage Server (performs operation)
     - Client ← Storage Server (receives result)

3. **File Mapping**:
   - Name Server maintains a mapping of files to storage servers
   - When a file is created, NS assigns it to a storage server (round-robin)
   - Storage servers send their file lists during registration

## Available Commands

```
VIEW [-a] [-l] [-al]     - List files
READ <filename>          - Read file content
CREATE <filename>        - Create new file
WRITE <filename> <sent#> - Write to file sentence
  <word_index> <content> - Update word at index
  ETIRW                  - Finish writing
UNDO <filename>          - Undo last change
INFO <filename>          - Get file information
DELETE <filename>        - Delete file
STREAM <filename>        - Stream file content (word-by-word)
LIST                     - List all users
ADDACCESS -R/-W <file> <user> - Grant access
REMACCESS <file> <user>  - Remove access
EXEC <filename>          - Execute file as commands
HELP                     - Show help
EXIT                     - Quit
```

## Example Session

```
# Terminal 1: Start Name Server
cd name_server
bin\name_server.exe

# Terminal 2: Start Storage Server
cd storage_server
bin\storage_server.exe -n 8080

# Terminal 3: Run Client
cd client_server
bin\client.exe

# In client:
Enter your username: alice

alice@dfs> CREATE test.txt
File Created Successfully!

alice@dfs> WRITE test.txt 0
Client: 1 Hello World!
Client: ETIRW
Write Successful!

alice@dfs> READ test.txt
Hello World!

alice@dfs> EXIT
```

## Configuration

### Storage Server Options
```
-h, --host HOST           Server host (default: localhost)
-n, --nm-port PORT        Name server port (default: 9090, use 8080 to match NS)
-c, --client-port PORT    Client port (default: 9091)
-s, --storage-path PATH   Storage directory (default: storage_data)
```

### Name Server
- Port: 8080 (hardcoded in `name_server/src/name_server.c`)
- Max storage servers: 128
- Max file mappings: 2048

### Client
- Name Server IP: 127.0.0.1 (hardcoded in `client_server/include/client.h`)
- Name Server Port: 8080

## Implementation Details

### Storage Server Registration
Storage servers send a registration string:
```
STORAGE_SERVER|<ip>|<nm_port>|<client_port>|<file1>|<file2>|...
```

The Name Server:
1. Registers the storage server
2. Maps all files to that server's index
3. Responds to client queries with the appropriate storage server IP/port

### Request/Response Protocol
- Binary protocol using `request_t` and `response_t` structures
- Client sends `request_t` to Name Server
- Name Server responds with `response_t` (includes storage server IP/port when needed)
- Client connects directly to Storage Server for data operations

### File Operations
All file operations are handled by the Storage Server:
- **CREATE**: Creates empty file, adds owner to access list
- **READ**: Returns file content if user has read access
- **WRITE**: Supports sentence-level locking and word-level edits
- **UNDO**: Reverts to previous state (single level)
- **DELETE**: Only owner can delete
- **ACCESS**: Owner can grant/revoke read/write access

## Troubleshooting

### Name Server won't start
- Check if port 8080 is already in use
- Run: `netstat -an | findstr 8080`

### Storage Server can't connect
- Ensure Name Server is running first
- Check that `-n 8080` flag is used to match NS port
- Verify firewall settings

### Client can't connect
- Ensure Name Server is running
- Check `NAME_SERVER_IP` and `NAME_SERVER_PORT` in `client_server/include/client.h`

### "File not found" errors
- Storage Server may not have registered properly
- Check Storage Server logs
- Restart Storage Server after Name Server is up

## Known Limitations

1. **Single Name Server**: No fault tolerance for Name Server
2. **No persistence**: Name Server file mappings are in-memory only
3. **Basic load balancing**: Round-robin file assignment
4. **Windows-specific**: Uses Windows sockets (Winsock2)
5. **No encryption**: All communication is plaintext

## Next Steps

To implement additional features:
- [ ] Add efficient search (hash map/trie) in Name Server
- [ ] Implement caching for recent file lookups
- [ ] Add replication support for fault tolerance
- [ ] Implement EXEC command (execute file as shell commands)
- [ ] Add hierarchical folder structure
- [ ] Implement checkpointing feature
- [ ] Add user request access workflow

## File Structure

```
course-project-solaris/
├── name_server/
│   ├── include/ns.h
│   ├── src/name_server.c
│   ├── bin/name_server.exe
│   └── Makefile
├── storage_server/
│   ├── include/*.h
│   ├── src/*.c
│   ├── bin/storage_server.exe
│   └── Makefile
├── client_server/
│   ├── include/*.h
│   ├── source/*.c
│   ├── bin/client.exe
│   └── makefile
├── build_all.bat
├── run_demo.bat
└── INTEGRATION.md (this file)
```
