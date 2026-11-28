import argparse
import os
import subprocess
import sys
import time
from functools import partial
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
import threading

def main():
    p = argparse.ArgumentParser()
    p.add_argument('directory')
    args = p.parse_args()

    directory = os.path.abspath(args.directory)
    if not os.path.isdir(directory):
        sys.exit(f"Error: {directory} is not a valid directory")

    handler = partial(SimpleHTTPRequestHandler, directory=directory)
    try:
        httpd = ThreadingHTTPServer(('127.0.0.1', 8000), handler)
    except OSError as e:
        sys.exit(f"Could not bind port 8000: {e}")

    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    print("Serving at http://127.0.0.1:8000/DianeDaggers.html")

    subprocess.Popen(
        ['chromium-browser', '--incognito', 'http://127.0.0.1:8000/DianeDaggers.html'],
        stderr=subprocess.DEVNULL,
    )

    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        httpd.shutdown()

if __name__ == '__main__':
    main()
