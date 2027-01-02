# BPrintJob

- Header: `<PrintJob.h>`
- Kit: interface
- Commit: 8ef060a273ba52e98d99f49b9ad3c5ae775e326e

Writes a spool file and asks the print server to print it. `GetPrintServerMessenger` addresses the server as `"application/x-vnd.Be-PSRV"`. `ConfigPage()` and `ConfigJob()` block in `PrintServerMessenger::SendRequest` until the server's setup window replies. The server shows one setup dialog. A second request while that dialog is open gets `B_BUSY`, and `SendRequest` treats any reply whose `what` is not `'okok'` as failure.

`Cancel` from the dialog sends `'canc'`. `OK` sends `'okok'` after `FillSettings`. For a job dialog the server uses first page 1 and last page 9999 unless the page-range control is on. The constructor does not initialize the paper rectangle, the printable rectangle, the resolution, or the page numbers. See `docs/findings/BPrintJob-uninit-and-commit.md`.

## Methods

### Constructor

```cpp
BPrintJob(const char* name);
```

Sets the error to `B_NO_INIT`, clears the spool-file header, and leaves the setup messages `NULL`. A non-empty `name` is copied with `strdup` into the job name. `NULL` or `""` leaves the job name `NULL`. It allocates a page header and zeroes it when `new` returns non-`NULL`. The paper size, usable size, resolution, and first and last page are not written here.

Source: `src/kanso/kits/interface/PrintJob.cpp:155`

### Destructor

```cpp
virtual ~BPrintJob();
```

Calls `CancelJob()`, frees the job name, and deletes the setup message, the default setup message, and the page header. `CancelJob()` removes the spool file only when a `BFile` is still open.

Source: `src/kanso/kits/interface/PrintJob.cpp:176`

### BeginJob

```cpp
void BeginJob();
```

Sets the error to `B_ERROR` and returns if a spool file is already open, the page header was not allocated, or there is no setup message. It looks up `B_USER_PRINTERS_DIRECTORY`, asks the print server for the active printer (`PSRV_GET_ACTIVE_PRINTER`), and creates `directory/printer/<name>@<system_time()/1000>`. The path is copied into a 256-byte buffer with `strlcpy`. It writes a `print_file_header` with version `1 << 16`, page count 0, and `first_page` of -1, flattens the setup message, and writes an empty page header. A failed directory, printer name, path, file, or header write leaves the error at `B_ERROR`. A failed file or header write also calls `CancelJob()`. Success sets the error to `B_OK` and clears the abort flag.

`_GetMangledName` prints `fPrintJobName` with `%s`. The constructor leaves that pointer `NULL` when the name is empty.

Source: `src/kanso/kits/interface/PrintJob.cpp:222`

### CommitJob

```cpp
void CommitJob();
```

Returns if no spool file is open. If the page count is 0, it shows an alert `"No pages to print!"` and calls `CancelJob()`. Otherwise it finishes the last page, rewrites the file header at offset 0, and writes the node type and the attributes for page count, job name, printer, status `"waiting"`, and the application's signature. It then deletes the `BFile`, sets the error to `B_ERROR`, and sends the print server `PSRV_PRINT_SPOOLED_JOB` with `"JobName"` and `"Spool File"`. The server calls `fWorker->Add(path, job)` and replies. This method ignores that reply. After a commit, `CanContinue()` is false because the error is `B_ERROR`.

The job-name attribute uses `strlen(fPrintJobName)`. A `NULL` job name does not get a check here. `be_app->GetAppInfo` is called with no `NULL` check on `be_app`.

Source: `src/kanso/kits/interface/PrintJob.cpp:291`

### ConfigJob

```cpp
status_t ConfigJob();
```

Sends `PSRV_SHOW_PRINT_SETUP` with a copy of the current setup message, or a message with only that `what` when there is no setup yet. It blocks until the server replies. On failure the old setup is kept and the status is `B_ERROR` when the server is missing or the reply is not `'okok'`, or the create-semaphore error from `SendRequest`. On success it deletes the old setup, stores the reply, and runs `_HandlePrintSetup`. That reads the paper rectangle, the printable rectangle, the resolutions, and `"first_page"` / `"last_page"` under the print-server field names. If either page field is missing it returns `B_ERROR` and still keeps the new message. Success sets the error to `B_OK` and returns `B_OK`.

Source: `src/kanso/kits/interface/PrintJob.cpp:204`

### CancelJob

```cpp
void CancelJob();
```

Returns if no spool file is open. Otherwise it sets the abort flag, removes `fSpoolFileName` with `BEntry::Remove`, deletes the `BFile`, and sets that pointer to `NULL`. It does not change `fError`. `CanContinue()` becomes false because of the abort flag.

Source: `src/kanso/kits/interface/PrintJob.cpp:348`

### ConfigPage

```cpp
status_t ConfigPage();
```

Sends `PSRV_SHOW_PAGE_SETUP` the same way `ConfigJob()` sends the job setup, and blocks for the reply. On failure the old setup is kept and the error from `SendRequest` is returned. On success it replaces the setup message and copies the printable rectangle, the paper rectangle, and the x and y resolutions out of the reply. It returns `B_OK` even when those fields are missing. It does not read the page range and it does not set `fError`.

Source: `src/kanso/kits/interface/PrintJob.cpp:188`

### SpoolPage

```cpp
void SpoolPage();
```

Returns if no spool file is open, or if the current page header has a picture count of 0. Otherwise it increments `page_count`, and when a previous page header was written it patches that header's `next_page` to the current end of the file. It then writes a new empty page header at the end. Write errors are not checked.

Source: `src/kanso/kits/interface/PrintJob.cpp:361`

### CanContinue

```cpp
bool CanContinue();
```

Returns true only when `fError` is `B_OK` and the abort flag is 0. Fresh objects return false (`B_NO_INIT`). `BeginJob()` success makes it true. `CommitJob()` sets `B_ERROR` before notifying the server, so it is false after a commit. `CancelJob()` sets the abort flag.

Source: `src/kanso/kits/interface/PrintJob.cpp:384`

### DrawView

```cpp
virtual void DrawView(BView* view, BRect rect, BPoint where);
```

Returns if no spool file is open or `view` is `NULL`. If `LockLooper()` fails, it returns without drawing. Otherwise it records a picture: the view's print rect is set, the origin is shifted by `B_ORIGIN - rect.LeftTop()`, clipping is `rect`, a non-transparent view color is filled, and `Draw()` runs with `fIsPrinting` set when `B_WILL_DRAW` is set. Visible children are recorded the same way for the intersection of the rect with the child. If `B_DRAW_ON_CHILDREN` is set, `DrawAfterChildren()` is recorded after the children. The picture is appended to the spool file as a `BPoint`, a `BRect`, and a flattened `BPicture`, and the page's picture count increases. The looper is unlocked afterward.

Source: `src/kanso/kits/interface/PrintJob.cpp:392`

### Settings

```cpp
BMessage* Settings();
```

Returns `NULL` when there is no setup message. Otherwise it returns `new BMessage(*fSetupMessage)`. The caller owns that copy. The job keeps its own message.

Source: `src/kanso/kits/interface/PrintJob.cpp:410`

### SetSettings

```cpp
void SetSettings(BMessage* archive);
```

When `archive` is not `NULL`, runs `_HandlePrintSetup` on it, which copies paper, printable rect, resolution, and first and last page when those fields exist. It then deletes the previous setup message and stores `archive`, including `NULL`. The job owns the pointer after this call. It does not set `fError`.

Source: `src/kanso/kits/interface/PrintJob.cpp:420`

### IsSettingsMessageValid

```cpp
bool IsSettingsMessageValid(BMessage* archive) const;
```

Returns false if the print server does not yield an active printer name, if `archive` is `NULL`, or if `archive` has no `"printer_name"` string equal to that active name. The comparison is `strcmp` of the server's current printer and that field. It does not look at paper size or page range. The printer name from the server is freed before returning.

Source: `src/kanso/kits/interface/PrintJob.cpp:431`

### PaperRect

```cpp
BRect PaperRect();
```

If no default setup has been loaded, asks the server for `PSRV_GET_DEFAULT_SETTINGS` and, when the job has no setup message yet, copies fields out of that reply with `_HandlePrintSetup`. It then returns `fPaperSize`. The constructor does not set `fPaperSize`. A failed load or a reply without the paper field leaves the previous bits in that rectangle.

Source: `src/kanso/kits/interface/PrintJob.cpp:451`

### PrintableRect

```cpp
BRect PrintableRect();
```

Loads the default settings the same way `PaperRect()` does, then returns `fUsableSize`. The constructor does not set `fUsableSize`.

Source: `src/kanso/kits/interface/PrintJob.cpp:461`

### GetResolution

```cpp
void GetResolution(int32* xDPI, int32* yDPI);
```

Loads the default settings the same way `PaperRect()` does. Writes `fXResolution` through `xDPI` when that pointer is not `NULL`, and `fYResolution` through `yDPI` when that pointer is not `NULL`. The constructor does not set either short. The values are stored as `short` and returned as `int32`.

Source: `src/kanso/kits/interface/PrintJob.cpp:471`

### FirstPage

```cpp
int32 FirstPage();
```

Returns `fFirstPage`. Nothing in the constructor writes it. `ConfigJob()` and `SetSettings()` write it when the message contains the first-page field. `ConfigPage()` does not.

Source: `src/kanso/kits/interface/PrintJob.cpp:485`

### LastPage

```cpp
int32 LastPage();
```

Returns `fLastPage`. Nothing in the constructor writes it. `ConfigJob()` and `SetSettings()` write it when the message contains the last-page field. The job dialog's default last page, when the range control is off, is 9999.

Source: `src/kanso/kits/interface/PrintJob.cpp:492`

### PrinterType

```cpp
int32 PrinterType(void* type = NULL) const;
```

Ignores `type`. Sends `PSRV_GET_ACTIVE_PRINTER` to the print server. If the messenger is invalid, or the reply has no `"color"` int32, it returns `B_COLOR_PRINTER`. Otherwise it returns that int32. The server sets `"color"` to 1 when the active printer record is missing or the printer is marked color, and to 0 otherwise. `B_BW_PRINTER` is 0 and `B_COLOR_PRINTER` is 1.

Source: `src/kanso/kits/interface/PrintJob.cpp:499`
