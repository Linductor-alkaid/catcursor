#!/usr/bin/python3
"""Session-side launcher. Package installation never touches a user's settings."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

from gi.repository import Gio, GLib

PREFIX = Path(__file__).resolve().parents[1]
APP = PREFIX / 'lib/catcursor/catcursor'
UUID = 'catcursor@local'
EXTENSION = PREFIX / 'share/gnome-shell/extensions' / UUID
THEME = 'CatCursor'
SHELL = 'org.gnome.Shell'
EXTENSIONS = 'org.gnome.Shell.Extensions'


def run(*args):
    os.execv(APP, [str(APP), *args])


def ask(title, message, *options):
    import gi
    gi.require_version('Gtk', '3.0')
    from gi.repository import Gtk
    if not Gtk.init_check()[0]:
        sys.exit(f'{title}: {message}')
    dialog = Gtk.MessageDialog(text=title)
    dialog.set_title('Cat Cursor')
    dialog.set_icon_name('io.github.catcursor.Desktop')
    dialog.format_secondary_text(message)
    dialog.add_button('取消' if options else '关闭', Gtk.ResponseType.CANCEL)
    for i, text in enumerate(options, 1):
        dialog.add_button(text, i)
    choice = dialog.run()
    dialog.destroy()
    return choice


class Theme:
    """Remember only a theme we actually replaced, separately for each desktop."""
    def __init__(self, desktop):
        self.kde = 'KDE' in desktop
        self.reader = shutil.which('kreadconfig6') or shutil.which('kreadconfig5')
        self.settings = None
        if not self.kde and 'GNOME' in desktop:
            schema = 'org.gnome.desktop.interface'
            source = Gio.SettingsSchemaSource.get_default()
            if source and source.lookup(schema, True):
                self.settings = Gio.Settings.new(schema)
        self.backup = Path(GLib.get_user_config_dir()) / 'catcursor' / (
            'previous-kde-theme' if self.kde else 'previous-gnome-theme')

    def available(self):
        if self.kde:
            return self.reader and shutil.which('plasma-apply-cursortheme')
        return self.settings and self.settings.is_writable('cursor-theme')

    def current(self):
        if self.kde:
            current = subprocess.check_output([self.reader, '--file', 'kcminputrc', '--group', 'Mouse',
                                               '--key', 'cursorTheme', '--default', 'default'],
                                              text=True, timeout=5).strip()
            if current and current != 'default':
                return current
            # Plasma's theme picker omits aliases. Resolve the default before
            # replacing it, so the saved name can also be passed to its CLI.
            for base in os.environ.get('XCURSOR_PATH', '~/.icons:/usr/share/icons').split(':'):
                if not base:
                    continue
                alias = Path(base).expanduser() / 'default'
                if alias.is_symlink() and alias.is_dir():
                    return alias.resolve().name
                if (alias / 'index.theme').is_file():
                    info = GLib.KeyFile.new()
                    info.load_from_file(str(alias / 'index.theme'), GLib.KeyFileFlags.NONE)
                    if info.has_group('Icon Theme') and 'Inherits' in info.get_keys('Icon Theme')[0]:
                        return info.get_string('Icon Theme', 'Inherits').split(',')[0].strip()
            raise RuntimeError('无法确定当前 KDE 默认光标，请在系统设置中手动切换。')
        return self.settings.get_string('cursor-theme')

    def set(self, name):
        if self.kde:
            subprocess.run(['plasma-apply-cursortheme', '--', name], check=True, timeout=15)
        else:
            if not self.settings.set_string('cursor-theme', name):
                raise RuntimeError('桌面不允许修改光标主题。')
            Gio.Settings.sync()

    def apply(self):
        old = self.current()
        if old == THEME:
            return
        self.backup.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        if not GLib.file_set_contents(str(self.backup), old.encode()):
            raise RuntimeError('无法备份现有光标主题。')
        self.set(THEME)

    def restore(self):
        if not self.available() or not self.backup.exists():
            return False
        # Never undo a subsequent manual change in the desktop control panel.
        changed = self.current() == THEME
        if changed:
            self.set(self.backup.read_text(encoding='utf-8'))
        self.backup.unlink()
        return changed


def call(bus, interface, method, signature, *args):
    return bus.call_sync(SHELL, '/org/gnome/Shell', interface, method, GLib.Variant(signature, args),
                         None, Gio.DBusCallFlags.NO_AUTO_START, 3000, None).unpack()[0]


def gnome(bus, theme):
    """Use Shell's own extension manager. Never enable unknown user overrides."""
    metadata = json.loads((EXTENSION / 'metadata.json').read_text(encoding='utf-8'))
    version = call(bus, 'org.freedesktop.DBus.Properties', 'Get', '(ss)', SHELL, 'ShellVersion')
    if version.split('.')[0] not in metadata['shell-version']:
        return f'GNOME {version} 暂不支持完整交互。'
    info = call(bus, EXTENSIONS, 'GetExtensionInfo', '(s)', UUID)
    if not info:
        return 'GNOME 尚未发现扩展。请保存工作，注销并重新登录，再启动 Cat Cursor 以启用完整交互。'
    if info.get('path') != str(EXTENSION):
        return '检测到同名的用户扩展。请先禁用并移走旧版 catcursor@local，再注销、重新登录。'
    if info.get('version') != metadata['version']:
        return 'GNOME 仍在使用旧版扩展，请注销并重新登录。'
    if info.get('error'):
        return f"扩展加载失败：{info['error']}"
    enable = info.get('state') != 1
    if enable:
        if not call(bus, 'org.freedesktop.DBus.Properties', 'Get', '(ss)', EXTENSIONS, 'UserExtensionsEnabled'):
            return 'GNOME 已全局禁用扩展。若需要完整交互，请自行在「扩展」中打开总开关。'
        if ask('启用 Cat Cursor 桌面跟随？',
               '此扩展在 GNOME Shell 内运行，能读取全局指针位置、鼠标按键和滚轮事件。'
               '仅在运行小猫时观察鼠标，不记录轨迹。可在「扩展」中停用。\n\n'
               '非官方学习复刻，请支持 Bitan Paul 原版。', '启用并启动') != 1:
            sys.exit(0)
    # Restore before starting the renderer so it never picks up two cats.
    theme.restore()
    if enable:
        if not call(bus, EXTENSIONS, 'EnableExtension', '(s)', UUID):
            return 'GNOME 拒绝启用扩展，请检查扩展设置。'
    # Enabling the ES module is asynchronous. Do not register a standalone
    # GtkApplication while the privileged Wayland client is starting.
    for _ in range(30):
        try:
            launched = bus.call_sync(SHELL, '/org/gnome/Shell/Extensions/CatCursor',
                                     EXTENSIONS + '.CatCursor', 'Launch', None, GLib.VariantType.new('(b)'),
                                     Gio.DBusCallFlags.NO_AUTO_START, 3000, None).unpack()[0]
        except GLib.Error as exc:
            if not exc.matches(Gio.dbus_error_quark(), Gio.DBusError.UNKNOWN_METHOD):
                raise
            time.sleep(.1)
            continue
        if launched:
            # Launch acknowledges spawning. A registered desktop layer (2)
            # can still be starting the desktop client or paused in the overview. Never
            # offer a second cursor on top of an existing layer.
            for _ in range(30):
                if subprocess.call([APP, '--active'], timeout=5) in (0, 2):
                    sys.exit(0)
                time.sleep(.12)
        break
    return '扩展未能启动，请检查 gnome-extensions info catcursor@local。'


def main(args):
    if args == ['--help']:
        print('catcursor [--play|--sheet|--bones|--workshop|--toggle|--recall|--active|--exit|--theme|--restore]')
        return 0
    if args and args not in (['--theme'], ['--restore'], ['--exit']):
        run(*args)
    desktop = os.environ.get('XDG_CURRENT_DESKTOP', '').upper().split(':')
    theme = Theme(desktop)
    if args == ['--exit']:
        try:
            restored = theme.restore()
        finally:
            code = subprocess.call([APP, '--exit'], timeout=5)
        return 0 if restored else code
    if args == ['--restore']:
        theme.restore()
        return 0
    if args == ['--theme']:
        if not theme.available():
            raise RuntimeError('请在桌面的光标主题设置中选择 Cat Cursor。')
        if subprocess.call([APP, '--active'], timeout=5) in (0, 2):
            raise RuntimeError('请先退出桌面跟随，再切换光标主题。')
        theme.apply()
        return 0
    if not os.environ.get('WAYLAND_DISPLAY') and os.environ.get('XDG_SESSION_TYPE') != 'wayland':
        theme.restore()
        run()
    bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
    owner = bus.call_sync('org.freedesktop.DBus', '/org/freedesktop/DBus', 'org.freedesktop.DBus',
                          'NameHasOwner', GLib.Variant('(s)', ('io.github.catcursor.Desktop',)),
                          None, Gio.DBusCallFlags.NONE, 3000, None).unpack()[0]
    if owner:
        run('--play')
    reason = '此 Wayland 桌面尚不支持全局交互。'
    if 'GNOME' in desktop:
        try:
            reason = gnome(bus, theme)
        except GLib.Error as exc:
            reason = f'无法连接 GNOME 扩展：{exc.message}'
    options = ['窗口试玩']
    if theme.available():
        reason += ('\n\n也可以只替换普通箭头为眨眼小猫，不含毛线球等交互。'
                   '主题会一直生效，运行 catcursor --exit 恢复。')
        options.append('使用小猫光标')
    else:
        reason += '\n\n可在桌面设置中手动选择 Cat Cursor 光标主题。'
    choice = ask('Cat Cursor · 兼容模式', reason, *options)
    if choice == 1:
        run('--play')
    if choice == 2:
        theme.apply()
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except (GLib.Error, OSError, RuntimeError, subprocess.SubprocessError) as error:
        ask('Cat Cursor 操作失败', str(error))
        sys.exit(1)
