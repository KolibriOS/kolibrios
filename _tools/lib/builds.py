import os
import shutil

from .network import download
from .constants import tools_cache

builds_host = "builds.kolibrios.org"

def builds_get(revision, path, output_path = None):
    url = f"https://{builds_host}/ci/{revision}/en_US/{path}"
    cached_path = f"{tools_cache}/{builds_host}/ci/{revision}/en_US/{path}"
    os.makedirs(os.path.dirname(cached_path), exist_ok = True)
    download(url, cached_path, skip_exist = True)
    if output_path != None:
        shutil.copyfile(cached_path, output_path)
        return output_path
    return cached_path

def builds_get_contents(revision, path):
    output_path = builds_get(revision, path)
    with open(output_path, "rb") as f:
        return f.read()

