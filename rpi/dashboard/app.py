import json
from pathlib import Path
from flask import Flask, render_template_string

app = Flask(__name__)

LOG_FILE = Path("/home/clumsyquest/telemetry/data.log")
HISTORY_SIZE = 20

PAGE = """
<!doctype html>
<html>
<head>
    <meta charset="utf-8">
    <meta http-equiv="refresh" content="3">
    <title>Secure Telemetry Dashboard</title>
    <style>
        body { font-family: monospace; background: #111; color: #eee; padding: 2em; }
        h1 { color: #4caf50; }
        table { border-collapse: collapse; width: 100%; margin-top: 1em; }
        th, td { border: 1px solid #333; padding: 6px 10px; text-align: left; }
        th { background: #222; }
        .latest { background: #1b3a1b; }
    </style>
</head>
<body>
    <h1>Secure Telemetry Gateway</h1>
    {% if latest %}
        <h2>Live</h2>
        <table>
            <tr>{% for k in latest.keys() %}<th>{{ k }}</th>{% endfor %}</tr>
            <tr class="latest">{% for v in latest.values() %}<td>{{ v }}</td>{% endfor %}</tr>
        </table>
    {% else %}
        <p>No data received yet.</p>
    {% endif %}

    <h2>History (last {{ history|length }})</h2>
    <table>
        {% if history %}
        <tr>{% for k in history[0].keys() %}<th>{{ k }}</th>{% endfor %}</tr>
        {% for row in history %}
        <tr>{% for v in row.values() %}<td>{{ v }}</td>{% endfor %}</tr>
        {% endfor %}
        {% endif %}
    </table>
</body>
</html>
"""

def read_log():
    if not LOG_FILE.exists():
        return []
    lines = LOG_FILE.read_text().strip().splitlines()
    readings = []
    for line in lines[-HISTORY_SIZE:]:
        try:
            obj = json.loads(line)
            flat = {"ts": obj["tp"], **obj["data"]}
            readings.append(flat)
        except (json.JSONDecodeError, KeyError):
            continue
    return readings

@app.route("/")
def dashboard():
    history = read_log()
    latest = history[-1] if history else None
    return render_template_string(PAGE, latest=latest, history=list(reversed(history)))

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
