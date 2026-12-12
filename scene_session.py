"""A private loopback session that leaves all editor state on Tk's thread."""

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from queue import Empty, Full, Queue
import secrets
from threading import Event, Thread
import traceback
from urllib.parse import urlsplit
import webbrowser


class SceneSession:
    def __init__(self, root, dispatch):
        self.root = root
        self.dispatch = dispatch
        self.requests = Queue(maxsize=32)
        self.prefix = '/' + secrets.token_urlsafe(24) + '/'
        template = Path(__file__).with_name('scene3d.html').read_text(encoding='utf-8')
        self.page = template.replace('__SCENE_DATA__', 'null', 1).encode()
        session = self

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *_args):
                pass

            def send(self, status, data, content='application/json'):
                self.send_response(status)
                self.send_header('Content-Type', content)
                self.send_header('Cache-Control', 'no-store')
                self.send_header('Referrer-Policy', 'no-referrer')
                self.send_header('X-Content-Type-Options', 'nosniff')
                self.end_headers()
                self.wfile.write(data)

            def do_GET(self):
                url = urlsplit(self.path)
                if url.path == session.prefix:
                    self.send(200, session.page, 'text/html; charset=utf-8')
                elif url.path == session.prefix + 'state':
                    self.request_editor('state', {})
                elif url.path == session.prefix + 'scene':
                    try:
                        cursor = tuple(int(field) for field in url.query.split('.')) if url.query else ()
                    except ValueError:
                        self.send(400, b'{}')
                        return
                    self.request_editor('scene', {'assets': cursor})
                else:
                    self.send(404, b'{}')

            def do_POST(self):
                if self.path != session.prefix + 'action':
                    self.send(404, b'{}')
                    return
                if self.headers.get('Origin') != session.origin or self.headers.get_content_type() != 'application/json':
                    self.send(403, b'{}')
                    return
                try:
                    size = int(self.headers.get('Content-Length', '0'))
                    if not 0 < size <= 16384:
                        raise ValueError()
                    data = json.loads(self.rfile.read(size))
                    if not isinstance(data, dict):
                        raise ValueError()
                except ValueError:
                    self.send(400, b'{}')
                    return
                self.request_editor('action', data)

            def request_editor(self, command, data):
                reply = Queue(maxsize=1)
                expired = Event()
                try:
                    session.requests.put_nowait((command, data, reply, expired))
                    status, result = reply.get(timeout=120)
                except (Empty, Full):
                    expired.set()
                    status, result = 503, b'{"error":"The desktop editor is busy."}'
                self.send(status, result)

        self.server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        self.origin = f'http://127.0.0.1:{self.server.server_port}'
        Thread(target=self.server.serve_forever, daemon=True).start()
        self.timer = root.after(40, self.process)

    def open(self):
        if not webbrowser.open(self.origin + self.prefix):
            raise OSError('Could not open the local 3D editor in the default browser.')

    def process(self):
        try:
            for _ in range(4):
                try:
                    command, data, reply, expired = self.requests.get_nowait()
                except Empty:
                    break
                if expired.is_set():
                    continue
                try:
                    result = self.dispatch(command, data)
                    payload = result if isinstance(result, bytes) else self.encode(result)
                    reply.put_nowait((200, payload))
                except (KeyError, OSError, TypeError, ValueError) as error:
                    reply.put_nowait((409, self.encode({'error': str(error)})))
                except Exception:
                    traceback.print_exc()
                    reply.put_nowait((500, b'{"error":"The desktop editor could not complete that action."}'))
        finally:
            self.timer = self.root.after(40, self.process)

    @staticmethod
    def encode(result):
        return json.dumps(result, separators=(',', ':'), allow_nan=False).encode()

    def close(self):
        self.root.after_cancel(self.timer)
        self.server.shutdown()
        self.server.server_close()
