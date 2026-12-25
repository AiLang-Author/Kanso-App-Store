# Core system components need a rewrite. EmailViews lists mail the
# mail daemon already stored and sends through the Mail kit. That kit
# does not work with modern mail servers, and the daemon is not
# imported. The sources stay in this directory. Do not build or
# package EmailViews until those components exist.
