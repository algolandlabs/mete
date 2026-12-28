# Editors {#editors}

An editor learns Mete from [`mete lsp`](#commands.lsp), the language server
inside the compiler: errors as you type, completion, hover, going to a
definition, references, renaming, the outline, colours by what a name is, and
the layout of `mete fmt`. The editor has to know two things: files that end in
`.mete` are Mete, and the command is `mete lsp`.

## Neovim {#editors.neovim}

Version 0.11 or later, in `init.lua`:

```lua
vim.filetype.add({ extension = { mete = "mete" } })
vim.lsp.config("mete", {
	cmd = { "mete", "lsp" },
	filetypes = { "mete" },
	root_markers = { "mete.toml", ".git" },
})
vim.lsp.enable("mete")
```

## Helix {#editors.helix}

In `~/.config/helix/languages.toml`:

```toml
[language-server.mete]
command = "mete"
args = ["lsp"]

[[language]]
name = "mete"
scope = "source.mete"
file-types = ["mete"]
roots = ["mete.toml"]
comment-token = "//"
indent = { tab-width = 4, unit = "\t" }
language-servers = ["mete"]
```

## Emacs {#editors.emacs}

Version 29 or later, with Eglot, in `init.el`:

```elisp
(define-derived-mode mete-mode prog-mode "Mete"
  (setq-local comment-start "// ")
  (setq-local indent-tabs-mode t)
  (setq-local tab-width 4))
(add-to-list 'auto-mode-alist '("\\.mete\\'" . mete-mode))
(with-eval-after-load 'eglot
  (add-to-list 'eglot-server-programs '(mete-mode . ("mete" "lsp"))))
```

## Any other {#editors.other}

- A language client: the command `mete lsp`, over stdin and stdout.
- Without one: `mete fmt --stdin` lays out what it is given, and
  `mete query --stdin FILE` gives the errors as JSON.
- Mete is indented with tabs, shown 4 wide.
- When nothing happens, look whether the editor finds `mete`: an editor
  started from the desktop may have another `PATH` than the shell.
