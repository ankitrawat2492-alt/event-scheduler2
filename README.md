# Campus Event Scheduler

A campus event scheduling app with two parts:

1. **Live website** (`index.html`): works on GitHub Pages, no server needed.
2. **C backend version** (`c-backend/`): the capstone core in C (struct, file
   handling, clash detection) served over HTTP with the
   [Mongoose](https://github.com/cesanta/mongoose) library.

## Website features

**For students**
- Browse events and festivals, search by name, venue or description
- Each event has a short description, venue, date(s) and daily time
- **Register as Participant** (will take part) or **Audience** (just watching),
  with separate seat limits for each
- **Festivals / big functions:** all events of a festival are shown together, and
  a student can register for several of them at once in one form
- Duplicate registration blocked; cannot join two events that overlap in time
- **Feedback box:** rate an event (1 to 5 stars) and leave a comment once it has started
- Average rating shown on each event

**For the admin (password protected)**
- Create festivals and add events (single-day or **multi-day**, with daily timings)
- Optionally attach an event to a festival
- Venue **clash detection** (same venue, overlapping dates and time)
- View registrations (participants and audience), remove registrations
- Read and remove feedback, delete events and festivals

## Admin login

Default password: `admin123`

To change it, open the website, press F12, open the Console and run
(replace `NEWPASSWORD`):

```js
crypto.subtle.digest("SHA-256", new TextEncoder().encode("NEWPASSWORD"))
  .then(b => console.log([...new Uint8Array(b)].map(x => x.toString(16).padStart(2, "0")).join("")))
```

Copy the printed value into `ADMIN_HASH` near the top of the `<script>` in `index.html`.

> Note: this is a front-end demo. The password check runs in the browser, and
> data is stored in the browser (localStorage), so it is not real security and
> data is not shared between different devices.

## Live website (GitHub Pages)

1. Push this repository to GitHub.
2. Go to **Settings -> Pages**.
3. Choose **Deploy from a branch**, branch **main**, folder **/ (root)**, then Save.
4. The site goes live at `https://YOUR-USERNAME.github.io/REPOSITORY-NAME/`

## C backend version

1. Install GCC (MSYS2 / MinGW-w64 on Windows).
2. Download `mongoose.c` and `mongoose.h` from the Mongoose repository and put
   them inside `c-backend/` next to `main.c`.
3. Run `c-backend/run.bat` (Windows), or on Linux/macOS:
   ```
   cd c-backend
   gcc main.c mongoose.c -o events
   ./events
   ```
4. Open http://localhost:8000

## Structure

```
.
├── index.html        # live website (GitHub Pages)
├── c-backend/
│   ├── main.c        # C logic + HTTP API
│   ├── run.bat       # compile and run (Windows)
│   └── web/
│       └── index.html
├── README.md
└── .gitignore
```
