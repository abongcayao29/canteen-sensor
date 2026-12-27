
from flask import Flask, render_template

app = Flask(__name__)


@app.route("/")
def dashboard():

    tables = [
        {"id": "Table 1", "status": "Available"},
        {"id": "Table 2", "status": "Occupied"},
        {"id": "Table 3", "status": "Available"}
    ]

    stalls = [
        {"id": "Stall 1", "status": "Open"},
        {"id": "Stall 2", "status": "Closed"}
    ]

    return render_template(
        "index.html",
        tables=tables,
        stalls=stalls
    )


if __name__ == "__main__":
    app.run(debug=True)
