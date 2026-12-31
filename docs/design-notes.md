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