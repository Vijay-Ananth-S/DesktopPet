"""Allows ``py -m desktoppet`` as an alternative way to start the app."""

from .launcher import main

raise SystemExit(main())
