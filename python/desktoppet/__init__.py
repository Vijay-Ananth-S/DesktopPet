"""Desktop Pet - Python launch wrapper.

The application itself is the compiled C++ program in ``desktoppet/bin``.
This package contains no application logic; it only starts that program.
"""

from importlib.metadata import PackageNotFoundError, version

try:
    __version__ = version("desktoppet")
except PackageNotFoundError:  # running from a source checkout
    __version__ = "0.0.0"
