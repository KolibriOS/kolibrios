import sys
import os
import re
import shutil
import subprocess

path_to_tools_workspace = os.path.dirname(os.path.abspath(__file__))
path_to_tools = os.path.dirname(path_to_tools_workspace)
sys.path.append(path_to_tools)

from lib.tup import run_tup

node_re = re.compile(r'^\s*(node_\d+)\s*\[(.*)\];\s*$')
label_re = re.compile(r'label="((?:[^"\\]|\\.)*)"')
shape_re = re.compile(r'shape="(\w+)"')
edge_re = re.compile(r'^\s*(node_\d+)\s*->\s*(node_\d+)\s*\[')
missing_tool_res = (
    re.compile(r"(?m)^.*?: (?:\d+: |line \d+: )?(\S+): "
               + r"(?:command )?not found\s*$"),
    re.compile(r"'([^']+)' is not recognized as an internal or "
               r"external command"),
)

def parse_graph(graph):
    nodes = {}
    for line in graph.splitlines():
        match = node_re.match(line)
        if match is None:
            continue
        label = label_re.search(match.group(2))
        shape = shape_re.search(match.group(2))
        if label is not None and shape is not None:
            nodes[match.group(1)] = (label.group(1), shape.group(1))

    commands = {node for node, (_, shape) in nodes.items()
                if shape == "rectangle"}
    outputs = set()
    inputs = set()
    parents = {}
    for line in graph.splitlines():
        match = edge_re.match(line)
        if match is None:
            continue
        source, target = match.groups()
        if target in commands and nodes[source][1] == "oval":
            outputs.add(source)
        # Directory membership is the sticky link (arrowtail=odot); a solid
        # link between groups does not name a parent.
        if ('arrowtail=odot' in line and target in nodes
                and nodes[target][1] in ("house", "diamond")):
            parents[source] = target

    # Only a command of this directory makes its input an intermediate: a
    # command of another directory that --stickies brought in consumes its own
    # inputs, not this directory's program.
    for line in graph.splitlines():
        match = edge_re.match(line)
        if match is None:
            continue
        source, target = match.groups()
        if source in commands and in_scope(nodes, source, parents):
            inputs.add(target)
    return nodes, outputs, inputs, parents

def output_name(nodes, node, parents = None):
    name = re.sub(r"\\n\d+$", "", nodes[node][0])
    # A file node carries its basename only; the directory nodes above it
    # name the rest of the path up to the root of the scoped graph.
    if parents is None:
        return name
    parts = []
    seen = {node}
    parent = parents.get(node)
    while parent is not None and parent not in seen:
        seen.add(parent)
        if nodes[parent][1] not in ("house", "diamond"):
            break
        if parent not in parents:
            break
        parts.append(re.sub(r"\\n\d+$", "", nodes[parent][0]))
        parent = parents.get(parent)
    return "/".join(parts[::-1] + [name])

def in_scope(nodes, node, parents):
    # The scoped root is labelled "." or the directory name; a node whose
    # chain ends anywhere else belongs to another directory.
    top = None
    seen = {node}
    parent = parents.get(node)
    while parent is not None and parent not in seen:
        seen.add(parent)
        top = parent
        parent = parents.get(parent)
    if top is None:
        return False
    # Tup appends "\n<node id>" to every label but the root's.
    label = re.sub(r"\\n\d*$", "", nodes[top][0]).lower()
    return label in (".", os.path.basename(os.getcwd()).lower())

def sorted_outputs(outputs):
    return sorted(outputs, key = lambda name: int(name[5:]))

def get_program_from_graph(graph):
    nodes, outputs, inputs, parents = parse_graph(graph)
    sinks = []
    for node in sorted_outputs(outputs):
        if node in inputs or not in_scope(nodes, node, parents):
            continue
        name = output_name(nodes, node, parents)
        if name.endswith(".inc"):
            continue
        sinks.append(name)

    # Tup has no notion of a program: prefer the output named after the
    # directory, then the first output of the directory's first rule. The exact
    # name goes before the stem, so `fara` wins over `fara.map`.
    directory = os.path.basename(os.getcwd()).lower()
    for name in sinks:
        if os.path.basename(name).lower() == directory:
            return name
    for name in sinks:
        if os.path.splitext(os.path.basename(name))[0].lower() == directory:
            return name
    return sinks[0] if sinks else None

def get_outputs_from_graph(graph):
    nodes, outputs, _, parents = parse_graph(graph)
    # An output written outside the rule directory has no directory chain
    # in the graph, so its path is unknown and it is left in place.
    return [output_name(nodes, node, parents)
            for node in sorted_outputs(outputs)
            if in_scope(nodes, node, parents)]

def report_missing_tools(output):
    tools = set()
    for missing_tool_re in missing_tool_res:
        for match in missing_tool_re.finditer(output):
            tools.add(match.group(1))
    tools = [tool for tool in sorted(tools) if shutil.which(tool) is None]
    if not tools:
        return
    print("Sorry, I can't find some tools:", file = sys.stderr)
    for tool in tools:
        print(f"- {tool}", file = sys.stderr)
    print("Possible solutions:", file = sys.stderr)
    print("- Run nix-shell in the repository root: shell.nix provides",
          file = sys.stderr)
    print("  the tools the project builds with", file = sys.stderr)
    print("- Add the tools to PATH", file = sys.stderr)

def build():
    # Build the current directory and below: a bare tup updates the whole tree.
    try:
        returncode, _, output = run_tup(["."])
    except OSError as error:
        print("tup failed:", error, file = sys.stderr)
        sys.exit(1)
    if returncode != 0:
        report_missing_tools(output)
        sys.exit(returncode)
    try:
        graph = run_tup(["graph", "--dirs", "--stickies", "."],
                        capture_stdout = True)[1]
    except (OSError, subprocess.CalledProcessError) as error:
        print("tup graph failed:", getattr(error, "stderr", None) or error,
              file = sys.stderr)
        sys.exit(1)
    return get_program_from_graph(graph)

def clean():
    try:
        graph = run_tup(["graph", "--dirs", "--stickies", "."],
                        capture_stdout = True)[1]
    except (OSError, subprocess.CalledProcessError):
        return
    for output_file in get_outputs_from_graph(graph):
        if os.path.exists(output_file):
            os.remove(output_file)

def main(argv):
    if len(argv) == 2 and argv[1] == "clean":
        clean()
    else:
        build()

if __name__ == "__main__":
    main(sys.argv)
