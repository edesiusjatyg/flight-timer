# Pinned NSIS build tool

`nsis-3.10.zip` is the unmodified official NSIS 3.10 Windows ZIP distribution,
downloaded from:

https://downloads.sourceforge.net/project/nsis/NSIS%203/3.10/nsis-3.10.zip

SHA-256: `fcdce3229717a2a148e7cda0ab5bdb667f39d8fb33ede1da8dabc336bd5ad110`

The digest was checked against the SourceForge release page and NSIS release
metadata, then recomputed locally. ZIP integrity was checked as well. The archive
is retained here because the Windows hosted runner received a different payload
from the remote download endpoint. Packaging verifies the pinned digest before
extracting it. Do not replace the expected hash with one from a failed download.

The archive contains its complete `COPYING` license file. The packaging script
copies it into the deployment's notices. This tool is used only to build the
portable launcher; it is not installed on the end user's computer.
