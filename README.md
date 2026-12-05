# slate

<img width="1920" height="1200" alt="image" src="https://github.com/user-attachments/assets/a3122329-d0b2-44ed-95a3-ea66e38955f3" />

A simple text editor written in C.

## Keybindings

| Key                                | Action            |
| ---------------------------------- | ----------------- |
| Ctrl-S                             | Save              |
| Ctrl-Q                             | Quit              |
| Ctrl-F                             | Search            |
| Arrows, Home, ENd, PgUp, PgDn keys | Move              |
| BAckspace, Del keys                | delete characters |

> > Remember: Ctrl-Q -> You have to press repeatedly if you have unsaved changes and want to exit the editor, Ctrl-F -> use arrow keys to cycle between matches in your code, Enter will accept and Esc will cancel the search

## Current features

- opend, edit and save files
- create a new file and save as
- incremental search
- Syntax highlighting for files (pretty basic looking)
- Status bar
- And message bar like nvim

## Build and run

Git clone the repo

```
git clone https://github.com/lxsh-S/slate.git
```

Move into the slate folder

```
cd slate/
```

Use make to compile the code into a binary

```
make
```

Run the editor by opening a file!

```
./slate [filename] #example -> ./slate newfile.c

```

Or if you want to create a new file

```
./slate
```

## Download from releases page

Get the compiled binary from releases page and follow this:

> Dont forget to make the downloaded binary executable!
```
chmod +x slate
```

- run editor with a premade file

```
./slate [filename]
```

- create a new file

```
./slate #youll later name it yourself when saving
```

## AI usage

- used opencode for debugging, only used the free models they provide.
