"""Stands in for typer. SearXNG makes its command line tools with it when it
starts, but the web service never runs them. The real one needs a Rust module."""


class Typer:
    def command(self, *_args, **_kwargs):
        return lambda function: function

    def __call__(self, *_args, **_kwargs):
        raise SystemExit("this command line tool is not in the Kanso package")
