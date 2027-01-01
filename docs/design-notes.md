# Design notes

## Logging

### Valid component override tag

| Tag                                   | Valid? |
| ------------------------------------- | ------ |
| `"Climate"`                           | Yes    |
| Single character                      | Yes    |
| Exactly `MAX_TAG_LENGTH` characters   | Yes    |
| More than `MAX_TAG_LENGTH` characters | No     |
| Empty string `""`                     | No     |
| `nullptr`                             | No     |

Tag comparison is case-sensitive. The length excludes the terminating null character.

### Component loglevel semantics

| Operation         | Behaviour with invalid tag                  |
| ----------------- | ------------------------------------------- |
| `put(tag, level)` | Returns `false`                             |
| `get(tag, level)` | Returns `false`; output parameter unchanged |
| `remove(tag)`     | Returns `false`                             |

### Public logger semantics

| Operation                    | Behaviour with invalid tag       |
| ---------------------------- | -------------------------------- |
| `set_log_level(tag, level)`  | Returns `false`                  |
| `get_log_level(tag)`         | Returns application-wide default |
| `reset_log_level(tag)`       | Returns `false`                  |
| `is_log_enabled(tag, level)` | Uses application-wide filtering  |

### Component capacity and reuse semantics

| Operation                       | Expected behaviour                 |
| ------------------------------- | ---------------------------------- |
| Insert into available slot      | Succeeds; size increases           |
| Update existing entry           | Succeeds; size unchanged           |
| Insert when full                | Fails; existing entries unaffected |
| Update existing entry when full | Succeeds                           |
| Remove existing entry when full | Succeeds; size decreases           |
| Insert after removal            | Succeeds; freed capacity reused    |
| Remove nonexistent entry        | Fails; size unchanged              |
| Clear full collection           | All capacity becomes available     |
| Any operation                   | Capacity remains constant          |

### format_log_message()

- Messages that fit are left unchanged.
- Truncated messages end with ...[truncated].
- The result is always null-terminated, provided capacity is greater than zero.
- Formatting errors produce [format error], where space permits.
- No dynamic memory allocation.

### logging API

| Situation                          | Expected behaviour               |
| ---------------------------------- | -------------------------------- |
| Tag omitted                        | Application-wide level           |
| Unknown valid tag (GET)            | Inherited application-wide level |
| Unknown valid tag (POST)           | Create component override        |
| Existing override (POST)           | Update override                  |
| Empty or invalid tag               | `400 Bad Request`                |
| Missing or invalid level           | `400 Bad Request`                |
| Malformed JSON                     | `400 Bad Request`                |
| Component override table full      | `409 Conflict`                   |
| Level exceeds compile-time ceiling | Accept it                        |
| Lowercase level name               | `400 Bad Request`                |

## Storage

### existence and creation

| Operation  | Condition                                | Return  |
| ---------- | ---------------------------------------- | ------- |
| `exists()` | File exists                              | `true`  |
| `exists()` | File doesn't exist                       | `false` |
| `create()` | File doesn't exist and creation succeeds | `true`  |
| `create()` | File already exists                      | `false` |
| `create()` | Creation fails                           | `false` |
| `remove()` | File exists and removal succeeds         | `true`  |
| `remove()` | File doesn't exist                       | `false` |
| `remove()` | Removal fails                            | `false` |

### Header

A successful create() means:
- A new file has been created.
- A complete, correctly populated header has been written.
- The file has been successfully closed.
- The file contains no records yet.
If writing the header fails, create() should return false and attempt to remove the incomplete file.

| File condition                         | `read_header()` |
| -------------------------------------- | --------------- |
| Complete header, no records            | `true`          |
| Complete header, followed by records   | `true`          |
| File doesn't exist                     | `false`         |
| Empty file                             | `false`         |
| Incomplete header                      | `false`         |
| Complete header with incorrect magic   | `true`          |
| Complete header with incorrect version | `true`          |
| Path refers to a directory             | `false`         |

### Append records

| Condition                                    | Result          |
| -------------------------------------------- | --------------- |
| Append to valid header-only file             | true            |
| Append to existing records                   | true            |
| Append multiple records                      | true            |
| Append zero records to a valid file          | true, no change |
| Null pointer with positive count             | false           |
| Null pointer with zero count to a valid file | true, no change |
| Missing file                                 | false           |
| Empty file without header                    | false           |
| Incomplete header                            | false           |
| Incompatible header                          | false           |
| File with partial trailing record            | false           |
| Write or close failure                       | false           |

There are a few deliberate design decisions here:
- Appending zero records is a successful no-op, provided the destination file is valid and aligned.
- append() does not implicitly create a file.
- Appending never implicitly repairs a damaged file.
- A failed physical write may leave a partial record. We'll address recovery separately.

### Read records

| Condition                     | Behaviour                     |
| ----------------------------- | ----------------------------- |
| Valid request                 | Return number of records read |
| Request extends beyond EOF    | Return available records      |
| Index equals record count     | Return 0                      |
| Index exceeds record count    | Return -1                     |
| Count is zero                 | Return 0                      |
| Null output pointer, 0 count  | Return 0                      |
| Null output pointer, positive count | Return -1               |
| Missing file                  | Return -1                     |
| Invalid header                | Return -1                     |
| Seek failure                  | Return -1                     |
| Read failure                  | Return -1                     |
| Partial trailing record       | Read complete records only    |
| Unused output buffer elements | Leave unchanged               |

Notice an important difference from appending: I would allow reading from an unaligned file.

| Condition                            | Return value          |
| ------------------------------------ | --------------------- |
| Request three of five records        | 3                     |
| Request ten of five records          | 5                     |
| Header-only file                     | 0                     |
| Zero count, valid file               | 0                     |
| Null pointer, zero count, valid file | 0                     |
| Null pointer, positive count         | \-1                   |
| Missing file                         | \-1                   |
| Invalid header                       | \-1                   |
| Partial trailing record              | Complete records only |

### RAII FileDescriptor

| Operation    | Behaviour                                                  |
| ------------ | ---------------------------------------------------------- |
| Constructor  | Takes ownership of the supplied descriptor                 |
| `get()`      | Returns the descriptor without transferring ownership      |
| `is_valid()` | Returns whether the object holds a non-negative descriptor |
| `close()`    | Closes the descriptor and relinquishes ownership           |
| Destructor   | Closes the descriptor if still owned                       |
| Copying      | Prohibited by the compiler                                 |

### file recovery (RecordStore)

| File condition                        | Return  | Action                  |
| ------------------------------------- | ------- | ----------------------- |
| Missing file                          | `false` | None                    |
| Directory                             | `false` | None                    |
| Empty file                            | `false` | None                    |
| Incomplete header                     | `false` | None                    |
| Invalid or incompatible header        | `false` | None                    |
| Valid header, no records              | `true`  | None                    |
| Valid, aligned file                   | `true`  | None                    |
| Valid header, partial trailing record | `true`  | Remove incomplete bytes |
| Truncation fails                      | `false` | Report error            |

### Thread safety
- Multiple threads may safely use the same RecordStore instance.

| Operation                     | Access                  |
| ----------------------------- | ----------------------- |
| `path()`                      | Immutable configuration |
| `record_type()`               | Immutable configuration |
| `record_version()`            | Immutable configuration |
| `header_size()`               | Compile-time constant   |
| `record_size()`               | Compile-time constant   |
| `exists()`                    | File inspection         |
| `file_size()`                 | File inspection         |
| `record_count()`              | File inspection         |
| `is_aligned()`                | File inspection         |
| `is_header_valid()`           | File inspection         |
| `read_header()`               | File reading            |
| `read()`, `first()`, `last()` | Record reading          |
| `create()`                    | File modification       |
| `remove()`                    | File modification       |
| `append()`                    | File modification       |
| `recover()`                   | File modification       |

For now, I'd use a single exclusive mutex for all filesystem operations, including reads.

### RecordTypes

It's worth reinforcing the distinction between the three fields we've designed into our file header.
| Field | Owned by  | Changes when  |
| ------| --------- | ------------- |
| `header_version` | RecordStore           | The file header format changes              |
| `record_type`    | Application registry  | A new kind of record is introduced          |
| `record_version` | Individual record definition | Its binary layout or interpretation changes |

I'd also establish two simple rules:
- Never reuse a previously allocated record type, even if it is retired.
- Never reset a record version for an existing record type.