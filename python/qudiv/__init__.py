"""Qudiv native mixed-dimensional quantum simulation."""
from importlib.metadata import version as _version
from ._native import *  # noqa: F403

__version__ = _version("qudiv")
