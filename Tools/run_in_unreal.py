"""Started by frames.ps1 inside the editor: runs one script, writes what it printed to a file, closes the editor.
FRAMES_SCRIPT the script, FRAMES_OUT the file, FRAMES_LOAD a map to open first. The last line is DONE or FAILED."""
import contextlib, io, os, time, traceback
import unreal
SCRIPT, OUT, LOAD = os.environ['FRAMES_SCRIPT'], os.environ['FRAMES_OUT'], os.environ.get('FRAMES_LOAD')

def run():
    text = io.StringIO()
    try:
        with contextlib.redirect_stdout(text):
            exec(compile(open(SCRIPT, encoding='utf-8-sig').read(), SCRIPT, 'exec'), {'__name__': '__main__', '__file__': SCRIPT})
        text.write('\nDONE')
    except BaseException: text.write('\n' + traceback.format_exc() + '\nFAILED')
    with open(OUT + '.part', 'w', encoding='utf-8') as f: f.write(text.getvalue())
    os.replace(OUT + '.part', OUT)
    unreal.SystemLibrary.quit_editor()

if LOAD:  # a map's walls can only be measured some moments after it was opened
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(LOAD); state = {'ticks': 0, 'from': time.time()}
    def wait(_):
        state['ticks'] += 1
        if state['ticks'] > 30 and time.time() - state['from'] > 4: unreal.unregister_slate_post_tick_callback(handle); run()
    handle = unreal.register_slate_post_tick_callback(wait)
else: run()