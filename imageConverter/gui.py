#!/usr/bin/env python3
"""
frame_converter.py - a simple window for turning photos into .bin files
for the e-paper photo frame.

Put this file in the same folder as photos2bin.py and run:
    python gui.py

Needs Pillow:            pip install pillow
iPhone (HEIC) photos:    pip install pillow-heif
"""

import json
import queue
import threading
from pathlib import Path

import tkinter as tk
from tkinter import ttk, filedialog, messagebox

from PIL import ImageTk

from img2Bin import convert_auto, safe_name, PHOTO_EXT, HEIC

PREVIEW_BOX = 400          
SETTINGS_FILE = Path.home() / ".frame_converter.json"


def load_settings():
    try:
        return json.loads(SETTINGS_FILE.read_text())
    except Exception:
        return {}


def save_settings(settings):
    try:
        SETTINGS_FILE.write_text(json.dumps(settings))
    except OSError:
        pass


def free_name(folder: Path, stem: str) -> str:
    name = base = safe_name(stem)
    n = 2
    while (folder / f"{name}.bin").exists():
        name = f"{base}_{n}"
        n += 1
    return name


def is_heic(path: Path) -> bool:
    return path.suffix.lower() in (".heic", ".heif")


class App:
    def __init__(self, root):
        self.root = root
        root.title("Photo frame converter")
        root.minsize(760, 520)

        self.settings = load_settings()
        self.photos = []            
        self.preview_img = None     
  
        self.messages = queue.Queue()
        self.total = 0

        self.mode = tk.StringVar(value=self.settings.get("mode", "fill"))
        self.out_dir = tk.StringVar(value=self.settings.get("out_dir", ""))
        self.status = tk.StringVar(value="Add some photos to begin.")
        self.preview_note = tk.StringVar(value="")

        self.build_window()

    def build_window(self):
        main = ttk.Frame(self.root, padding=12)
        main.grid(row=0, column=0, sticky="nsew")
        self.root.columnconfigure(0, weight=1)     
        self.root.rowconfigure(0, weight=1)
        main.columnconfigure(0, weight=1)
        main.rowconfigure(0, weight=1)

        left = ttk.Frame(main)
        left.grid(row=0, column=0, sticky="nsew")
        left.columnconfigure(0, weight=1)
        left.rowconfigure(1, weight=1)

        ttk.Label(left, text="Photos").grid(row=0, column=0, sticky="w")
        self.listbox = tk.Listbox(left, selectmode="extended", activestyle="none")
        self.listbox.grid(row=1, column=0, sticky="nsew")
        scroll = ttk.Scrollbar(left, command=self.listbox.yview)
        scroll.grid(row=1, column=1, sticky="ns")
        self.listbox.config(yscrollcommand=scroll.set)
        self.listbox.bind("<<ListboxSelect>>", lambda event: self.show_preview())

        buttons = ttk.Frame(left)
        buttons.grid(row=2, column=0, columnspan=2, sticky="w", pady=(6, 0))
        ttk.Button(buttons, text="Add photos…", command=self.add_photos).pack(side="left")
        ttk.Button(buttons, text="Remove", command=self.remove_selected).pack(side="left", padx=6)
        ttk.Button(buttons, text="Clear all", command=self.clear_all).pack(side="left")

        right = ttk.Frame(main, padding=(12, 0, 0, 0))
        right.grid(row=0, column=1, sticky="n")
        ttk.Label(right, text="How it will look on the frame").grid(row=0, column=0, sticky="w")
        self.canvas = tk.Canvas(right, width=PREVIEW_BOX, height=PREVIEW_BOX,
                                bg="#e4e4e4", highlightthickness=0)
        self.canvas.grid(row=1, column=0)
        ttk.Label(right, textvariable=self.preview_note, wraplength=PREVIEW_BOX,
                  justify="center").grid(row=2, column=0, pady=(6, 0))
        self.canvas_text("Click a photo to see it here")

        options = ttk.Frame(main)
        options.grid(row=1, column=0, columnspan=2, sticky="w", pady=(12, 4))
        ttk.Label(options, text="Photo size:").pack(side="left")
        ttk.Radiobutton(options, text="Fill the screen (trims the edges)", value="fill",
                        variable=self.mode, command=self.option_changed).pack(side="left", padx=6)
        ttk.Radiobutton(options, text="Whole photo (white bars)", value="fit",
                        variable=self.mode, command=self.option_changed).pack(side="left")

        save_row = ttk.Frame(main)
        save_row.grid(row=2, column=0, columnspan=2, sticky="ew", pady=4)
        ttk.Label(save_row, text="Save to:").pack(side="left")
        ttk.Entry(save_row, textvariable=self.out_dir, state="readonly").pack(
            side="left", fill="x", expand=True, padx=6)
        ttk.Button(save_row, text="Choose SD card…", command=self.choose_out_dir).pack(side="left")

        bottom = ttk.Frame(main)
        bottom.grid(row=3, column=0, columnspan=2, sticky="ew", pady=(8, 0))
        self.convert_button = ttk.Button(bottom, text="Convert", command=self.start_convert)
        self.convert_button.pack(side="left")
        self.progress = ttk.Progressbar(bottom, length=220, mode="determinate")
        self.progress.pack(side="left", padx=10)
        ttk.Label(bottom, textvariable=self.status).pack(side="left")

    def add_photos(self):
        patterns = " ".join(f"*{ext} *{ext.upper()}" for ext in sorted(PHOTO_EXT))
        files = filedialog.askopenfilenames(
            title="Choose photos",
            filetypes=[("Photos", patterns), ("All files", "*.*")],
            initialdir=self.settings.get("photo_dir") or str(Path.home()),
        )
        added = 0
        for f in files:
            path = Path(f)
            if path not in self.photos:
                self.photos.append(path)
                self.listbox.insert("end", path.name)
                added += 1
        if files:
            self.settings["photo_dir"] = str(Path(files[0]).parent)
            save_settings(self.settings)
        if added and not self.listbox.curselection():
            first_new = len(self.photos) - added
            self.listbox.selection_set(first_new)
            self.show_preview()
        self.show_count()

    def remove_selected(self):
        for index in reversed(self.listbox.curselection()):
            self.listbox.delete(index)
            del self.photos[index]
        self.canvas_text("Click a photo to see it here")
        self.show_count()

    def clear_all(self):
        self.listbox.delete(0, "end")
        self.photos.clear()
        self.canvas_text("Click a photo to see it here")
        self.show_count()

    def show_count(self):
        n = len(self.photos)
        self.status.set("Add some photos to begin." if n == 0 else
                        f"{n} photo{'s' if n != 1 else ''} ready.")

    def canvas_text(self, text):
        self.preview_note.set("")
        self.canvas.delete("all")
        self.canvas.create_text(PREVIEW_BOX // 2, PREVIEW_BOX // 2, text=text,
                                width=PREVIEW_BOX - 40, fill="#555", justify="center")

    def option_changed(self):
        self.settings["mode"] = self.mode.get()
        save_settings(self.settings)
        self.show_preview()

    def show_preview(self):
        selected = self.listbox.curselection()
        if not selected:
            return
        path = self.photos[selected[0]]
        if is_heic(path) and not HEIC:
            self.canvas_text("iPhone (HEIC) photos need an extra package:\n\npip install pillow-heif")
            return

        self.root.config(cursor="watch")
        self.root.update_idletasks()
        try:
            _, preview, landscape = convert_auto(path, self.mode.get())
        except Exception as error:
            self.canvas_text(f"Can't open this photo:\n\n{error}")
            return
        finally:
            self.root.config(cursor="")

        preview.thumbnail((PREVIEW_BOX, PREVIEW_BOX))
        self.preview_img = ImageTk.PhotoImage(preview) 
        self.canvas.delete("all")
        self.canvas.create_image(PREVIEW_BOX // 2, PREVIEW_BOX // 2, image=self.preview_img)
        self.preview_note.set("Landscape photo: turn the frame on its side to see it this way up "
                              "(the frame's top edge goes to the right)." if landscape else "")

    def choose_out_dir(self):
        folder = filedialog.askdirectory(title="Choose the SD card (or a folder)",
                                         initialdir=self.out_dir.get() or str(Path.home()))
        if folder:
            self.out_dir.set(folder)
            self.settings["out_dir"] = folder
            save_settings(self.settings)

    def start_convert(self):
        if not self.photos:
            messagebox.showinfo("No photos", "Add some photos first.")
            return
        out = Path(self.out_dir.get()) if self.out_dir.get() else None
        if out is None or not out.is_dir():
            messagebox.showwarning("Where to save?",
                                   "Choose the SD card first (the “Choose SD card…” button).\n\n"
                                   "If you already did, check that the card is still plugged in.")
            return

        self.convert_button.config(state="disabled")
        self.total = len(self.photos)
        self.progress.config(maximum=self.total, value=0)

        thread = threading.Thread(target=self.convert_all,
                                  args=(list(self.photos), out, self.mode.get()),
                                  daemon=True)
        thread.start()
        self.root.after(100, self.check_messages)

    def convert_all(self, photos, out, mode):
        done, landscapes, failed = 0, 0, []
        for i, path in enumerate(photos, 1):
            self.messages.put(("working", i, path.name))
            try:
                if is_heic(path) and not HEIC:
                    raise RuntimeError("needs 'pip install pillow-heif'")
                data, _, landscape = convert_auto(path, mode)
                name = free_name(out, path.stem)
                (out / f"{name}.bin").write_bytes(data)
                done += 1
                landscapes += landscape
            except Exception as error:
                failed.append(f"{path.name}: {error}")
            self.messages.put(("progress", i))
        self.messages.put(("finished", done, landscapes, failed))

    def check_messages(self):
        try:
            while True:
                message = self.messages.get_nowait()
                if message[0] == "working":
                    _, i, name = message
                    self.status.set(f"Converting {i} of {self.total}: {name}")
                elif message[0] == "progress":
                    self.progress.config(value=message[1])
                elif message[0] == "finished":
                    self.finished(*message[1:])
                    return                      
        except queue.Empty:
            pass
        self.root.after(100, self.check_messages)

    def finished(self, done, landscapes, failed):
        self.convert_button.config(state="normal")
        self.status.set(f"Done: {done} of {self.total} converted.")
        text = f"{done} photo{'s' if done != 1 else ''} saved to the SD card."
        if landscapes:
            text += (f"\n\n{landscapes} of them {'are' if landscapes != 1 else 'is'} landscape: "
                     "turn the frame on its side when one is showing.")
        if failed:
            text += "\n\nThese didn't work:\n" + "\n".join(failed[:10])
            if len(failed) > 10:
                text += f"\n…and {len(failed) - 10} more"
        text += "\n\nRemember to eject the SD card safely before taking it out."
        (messagebox.showwarning if failed else messagebox.showinfo)("Finished", text)


if __name__ == "__main__":
    root = tk.Tk()
    App(root)
    root.mainloop()