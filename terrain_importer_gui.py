"""Export PHSaD terrain assets or install them into the Iwo test copy."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox

ROOT = Path(__file__).resolve().parent
IMPORTER = ROOT / 'import_selection.py'
app = tk.Tk()
app.title('PHSaD to Pacific Gunner terrain')
app.geometry('860x700')
frame = tk.Frame(app, padx=12, pady=12)
frame.pack(fill='both', expand=True)
tk.Label(frame, text='Paste a selection copied from the PHSaD terrain viewer:', anchor='w').pack(fill='x')
text = tk.Text(frame, wrap='none', height=19, undo=True)
text.pack(fill='both', expand=True, pady=6)
status = tk.Label(frame, text='Ready.', anchor='w', wraplength=810, justify='left')
margin_var = tk.StringVar(value='')
margin_frame = tk.Frame(frame)
margin_frame.pack(fill='x')
tk.Label(margin_frame, text='Extra mesh samples per side:').pack(side='left')
tk.Entry(margin_frame, textvariable=margin_var, width=8).pack(side='left', padx=6)
tk.Label(margin_frame, text='Blank uses the pasted selection; visual only, collision stays inside.').pack(side='left')

def paste():
    try:
        value = app.clipboard_get()
    except tk.TclError:
        messagebox.showerror('Clipboard', 'The clipboard does not contain text.')
        return
    text.delete('1.0', 'end')
    text.insert('1.0', value)
    try:
        obj=json.loads(value[value.index('{'):])
        margin_var.set(str(obj.get('mesh_margin_samples', 0)))
    except (ValueError, TypeError, AttributeError):
        pass
    status.config(text='Selection pasted. Choose an export or installation option.')

def selection():
    content = text.get('1.0', 'end').strip()
    try:
        obj = json.loads(content[content.index('{'):])
        name = obj['region']
        chosen = obj['selection']
        if not isinstance(name, str) or not name.isalnum():
            raise ValueError('Invalid region name.')
        for key in ('column_start','column_end_exclusive','row_start','row_end_exclusive'):
            if type(chosen[key]) is not int:
                raise ValueError('Selection coordinates must be integers.')
        margin=int(margin_var.get()) if margin_var.get().strip() else obj.get('mesh_margin_samples',0)
        if type(margin) is not int:raise ValueError('Extra mesh samples must be a nonnegative whole number.')
        if margin<0:raise ValueError('Extra mesh samples must be a nonnegative whole number.')
        obj['mesh_margin_samples']=margin
        return json.dumps(obj),obj
    except (ValueError, KeyError, TypeError) as error:
        messagebox.showerror('Invalid selection', 'Paste the complete selection copied from the viewer.\n\n' + str(error))
        return None

def run_import(content, extra):
    terra_dir = filedialog.askdirectory(title='Choose the PHSaD Terra directory containing the .raw file')
    if not terra_dir:
        return False
    temp_name = None
    try:
        with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', suffix='.json', delete=False) as temp:
            temp.write(content)
            temp_name = temp.name
        result = subprocess.run([sys.executable, str(IMPORTER), temp_name, '--terra-dir', terra_dir, *extra],
                                capture_output=True, text=True, encoding='utf-8', errors='replace',
                                creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        if result.returncode:
            raise RuntimeError(result.stderr.strip() or result.stdout.strip() or 'Import failed.')
        return True
    except (OSError, RuntimeError) as error:
        messagebox.showerror('Terrain import failed', str(error))
        return False
    finally:
        if temp_name:
            Path(temp_name).unlink(missing_ok=True)

def package():
    parsed=selection()
    if not parsed:return
    content,obj=parsed; parent=filedialog.askdirectory(title='Choose where to create the terrain package',initialdir=str(ROOT))
    if not parent:return
    chosen=obj['selection']; n=chosen['column_end_exclusive']-chosen['column_start']
    folder=Path(parent)/f"PHSaD_{obj['region']}_{chosen['column_start']}_{chosen['row_start']}_{n}"
    if folder.exists():
        messagebox.showerror('Folder already exists', 'Choose another location, or rename the existing package:\n'+str(folder));return
    game = filedialog.askdirectory(title='Choose the Pacific Gunner installation for definition templates')
    if game and run_import(content,['--package',str(folder),'--game-dir',game]):
        status.config(text='Package saved: '+str(folder))
        messagebox.showinfo('Terrain package saved', 'Saved the heightmap, terrain meshes, definitions, and instructions:\n\n'+str(folder)+'\n\nOpen README.txt inside the package for installation steps.')

def save_map():
    parsed=selection()
    if not parsed:return
    content,obj=parsed;chosen=obj['selection']
    filename=filedialog.asksaveasfilename(title='Save heightmap only',initialdir=str(ROOT),initialfile=f"{obj['region']}_{chosen['column_start']}_{chosen['row_start']}.map",defaultextension='.map',filetypes=[('Pacific Gunner heightmap','*.map')])
    if filename and run_import(content,['--map-only',filename]):
        status.config(text='Heightmap saved: '+filename)
        messagebox.showinfo('Heightmap saved','Saved the heightmap. Use the complete package option to create matching visible terrain.')

def install_test():
    parsed=selection()
    if not parsed:return
    content,_=parsed
    game = filedialog.askdirectory(title='Choose the prepared Iwo test game folder')
    if game and run_import(content,['--install-iwo-test','--game-dir',game]):
        status.config(text='Installed in the Iwo test copy.')
        messagebox.showinfo('Installed in Iwo test', 'The terrain has replaced the current terrain in the Iwo test copy. Restart its game and use the existing water-on or water-off test level. The test copy’s observer heights were updated.')

buttons = tk.Frame(frame)
buttons.pack(fill='x', pady=4)
tk.Button(buttons,text='Paste from clipboard',command=paste).pack(side='left',padx=(0,6))
tk.Button(buttons,text='Save complete package…',command=package).pack(side='left',padx=(0,6))
tk.Button(buttons,text='Install in Iwo test',command=install_test).pack(side='left',padx=(0,6))
tk.Button(buttons,text='Save heightmap only…',command=save_map).pack(side='left')
status.pack(fill='x',pady=7)
tk.Label(frame,text='Complete package: heightmap, visible .x meshes, definitions, placement and installation instructions.\nSea deepens from -50 near shore to -400 over about 1500 game units. Land heights are unchanged.\nInstalling replaces the Iwo test terrain and adjusts its observers.',anchor='w',justify='left').pack(fill='x')
app.mainloop()
