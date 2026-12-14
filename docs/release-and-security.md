# Public-release readiness and credential safety

**Current assessment: NOT READY TO CHANGE VISIBILITY TO PUBLIC.**

The existing repository contains **hard-coded Wi-Fi credentials** in an acquisition sketch in the current tree, and credentials in the three-node firmware retained by historical Git commits. Changing visibility to public would expose repository history, not just its latest README and code. Even removing passwords from the current branch would leave historical secrets accessible.

## Required before public release

1. **Rotate all affected Wi-Fi credentials** (and inspect for any other passwords/tokens in every historical revision). Avoid reusing them.
2. Remove sensitive site-specific values from current code, moving configuration to an untracked local header or documented environment-specific template.
3. **Purge secrets from the entire Git history** using an appropriate Git history rewrite and verify all branches/tags; alternatively create a new clean-history public repository containing only reviewed and sanitized artifacts.
4. Perform a full secret scan and review dataset archives/notebook outputs for private information and accidental credentials.
5. Restore and verify the final distributed source code after sanitization.
6. Select an appropriate license and check third-party attribution/redistribution obligations before publishing.

## Known historical locations

- `data_collection/adxl_acc_data_collection.ino/adxl_acc_data_collection.ino.ino` (current main and historical)
- `Deployment_submodels/sub_model_1/` and possibly other earlier node sketches
- `Evaluation with X_test_data/Deployment_submodels_X_test_data -JSON/`

Exact password values are **intentionally not reproduced** in this documentation.

## Release strategy

Keep this repository private while reviewing the complete archive. A clean public history is preferable to exposing old Wi-Fi credentials. Once sanitized and reviewed, the dataset repository can point to the final public implementation.

**Visibility has not been changed by the documentation update.**
