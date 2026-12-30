"""Run one standalone example and check its observable behaviour."""
import os
import re
import subprocess
import sys
import threading
from collections import Counter
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

name, program = sys.argv[1:]


def require(condition, detail):
    if not condition:
        raise AssertionError(detail)


def run(*args, **kwargs):
    result = subprocess.run([program, *args], capture_output=True, text=True,
                            timeout=25, **kwargs)
    require(result.returncode == 0, (result.returncode, result.stdout, result.stderr))
    return result.stdout.strip()


def shared_memory():
    with subprocess.Popen([program], stdout=subprocess.PIPE, text=True) as writer:
        try:
            require(writer.stdout.readline().strip() == "Waiting for a second process...",
                    "Writer did not start")
            received = run()
            require(received.splitlines() == ["Received data: Hello from shared memory!",
                                              "Second process: exit"], received)
            rest, _ = writer.communicate(timeout=5)
            require(writer.returncode == 0 and rest.strip() == "First process: exit", rest)
        finally:
            if writer.poll() is None:
                writer.kill()


def download():
    paths = [f"/image{i:03d}.jpg" for i in range(1, 4)]
    requests = []

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path.startswith("/redirect/"):
                self.send_response(302)
                self.send_header("Location", paths[0])
                self.end_headers()
                return
            if self.path not in paths:
                self.send_error(404)
                return
            requests.append(self.path)
            body = b"x" * (paths.index(self.path) + 1)
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

    # Keep even a regression to the old external default off the public network.
    env = dict(os.environ, NO_PROXY="127.0.0.1", no_proxy="127.0.0.1")
    for scheme in ("http_proxy", "https_proxy", "all_proxy"):
        env[scheme] = env[scheme.upper()] = "http://127.0.0.1:1"
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        url = f"http://127.0.0.1:{server.server_port}"
        thread = threading.Thread(target=server.serve_forever)
        thread.start()
        try:
            for args in [[], ["--full", url], ["--small", "http://example.invalid"],
                         ["--small", "file:///"], ["--small", url + "?query"],
                         ["--small", "https://user@example.invalid"]]:
                rejected = subprocess.run([program, *args], env=env, capture_output=True,
                                          text=True, timeout=5)
                require(rejected.returncode == 2, rejected)
            require(not requests, requests)
            output = run("--small", url, env=env)
            require("Downloaded 6 bytes per run." in output, output)
            # One warm-up and one measured run for each implementation.
            require(Counter(requests) == Counter(paths * 4), requests)
            for suffix in ("/missing", "/redirect"):
                failed = subprocess.run([program, "--small", url + suffix],
                                        env=env, capture_output=True, text=True, timeout=10)
                require(failed.returncode == 1 and "Download failed:" in failed.stderr, failed)
            require(Counter(requests) == Counter(paths * 4), requests)
        finally:
            server.shutdown()
            thread.join()


def shopping(output):
    lines = output.splitlines()
    double = "Barron DOUBLED the bags of chips."
    add = "Olivia ADDED 3 bags of chips."
    require(Counter(lines[:-1]) == Counter({double: 5, add: 5}), output)
    total = 1
    for line in lines[:-1]:
        total = total * 2 if line == double else total + 3
    if name != "race_condition":
        require(total == 512, output)
    require(lines[-1].replace("_", " ") == f"We need to buy {total} bags of chips.", output)


def semaphore(output):
    active, done = set(), set()
    for line in output.splitlines():
        match = re.fullmatch(r"Thread (\d+)( done)?", line)
        require(match, line)
        worker = int(match[1])
        if match[2]:
            require(worker in active, output)
            active.remove(worker)
            done.add(worker)
        else:
            require(worker not in active | done, output)
            active.add(worker)
            require(len(active) <= 4, output)
    require(not active and done == set(range(10)), output)


# Each sequence must occur in order, ignoring unrelated explanatory text.
chat = ["Please enter a value", "longer than 2", "Jim received", "Barb received",
        "Message Sent!", "Barb received", "Hannah received", "Message Sent!"]
cards = ["Dear John,", "Dear Joan,", "Dear Brenda,", "John!!!", "Joan!!!", "Brenda!!!"]
shapes = "rhombus, triangle, square, circle,"
expected = {
    "future": ["Olivia responded with 42."],
    "divide_and_conquer": ["Total: 499999999500000000"],
    "measure_speedup": ["Total: 499999500000", "Speedup:"],
    "matrix_multiply": ["Verified 187 matrix entries."],
    "merge_sort": ["Verified 100 sorted elements."],
    "producer_consumer": ["Consumed sum: 49995000"],
    "pattern_chain-of-responsibility": ["Please enter a value", "not a valid email address", "Success!"],
    "pattern_combined_patterns_1": chat,
    "pattern_combined_patterns_2": chat,
    "pattern_combined_patterns_3": cards,
    "pattern_combined_patterns_4": cards,
    "pattern_combined_patterns_5": ["rhombus,", "rhombus, triangle,", "rhombus, triangle, square,", shapes],
    "pattern_combined_patterns_6": [shapes, "Trying to undo", shapes],
    "pattern_command": ["state: triangle,", "state: triangle, square, square, triangle,", "state:"],
    "pattern_interpreter": ["Five plus seven is: 12", "13 - (5 + 7) = 1"],
    "pattern_iterator": ["1, 2, 3, 4, 5, 6, 7,", "7, 6, 5, 4, 3, 2, 1,"],
    "pattern_mediator": ["Spouse's name textbox is NOT visible", "checkbox is checked",
                         "Spouse's name textbox is visible", "Submit button is NOT visible"],
    "pattern_memento": [shapes, "rhombus, triangle, square,", "rhombus, triangle, square, rhombus, triangle, square,"],
    "pattern_null-object": ["Task complete!", "file logs.txt: Task complete!", "api/logs: Task complete!"],
    "pattern_observer": ["Jim received", "Barb received", "Barb received", "Hannah received"],
    "pattern_state": ["PURCHASED", "IN_TRANSIT", "DELIVERED"],
    "pattern_strategy": ["Good morning Shaun", "Hi Shaun", "Hey Shaun", "Good morning Shaun"],
    "pattern_template-method": ["Just writing to say hi!", "Happy birthday!!", "Happy New Years!!!!"],
    "pattern_visitor": [f"to {dest}: {item}" for dest in ("database", "file")
                        for item in ("John, 40", "Eiffel Tower, Paris", "Chevrolet, Camaro")],
}

if name == "shared_memory":
    shared_memory()
elif name == "download_images":
    download()
elif name == "semaphore":
    semaphore(run())
elif name in ("barriers", "latch", "race_condition"):
    shopping(run())
elif name == "conditional_variables":
    output = run()
    people = re.findall(r"^Person (\d+) took 2 items and waited \d+ times\.$", output, re.M)
    require(sorted(people) == list("01234"), output)
else:
    output = run("--small") if name == "matrix_multiply" else run()
    position = 0
    for fragment in expected[name]:
        index = output.find(fragment, position)
        require(index >= 0, f"Missing {fragment!r} in:\n{output}")
        position = index + len(fragment)
