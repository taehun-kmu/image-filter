# ReadTheDocs Setup Guide

This guide explains how to configure ReadTheDocs for the image-filter documentation.

## Prerequisites

- GitHub repository with documentation
- ReadTheDocs account (sign up at https://readthedocs.org/)
- Admin access to the repository

## Setup Steps

### 1. Import Project to ReadTheDocs

1. Log in to ReadTheDocs: https://readthedocs.org/
2. Click "Import a Project"
3. Select the image-filter repository from GitHub
4. Click "Import"

### 2. Configure Project Settings

Go to **Admin** → **Settings** and configure:

**Basic Settings:**
- Name: `image-filter`
- Repository URL: `https://github.com/your-org/image-filter`
- Documentation type: `Sphinx Html`
- Language: `English`
- Programming Language: `C++`

**Advanced Settings:**
- Default version: `latest`
- Default branch: `main`
- Privacy Level: `Public`
- Build privacy level: `Public`

### 3. Configure Versions

Go to **Admin** → **Versions**:

**Active Versions:**
- ✓ `latest` (tracks main branch)
- ✓ `stable` (tracks latest release tag)
- ✓ Individual version tags (`v0.1.0`, `v0.2.0`, etc.)

**Version Settings:**
- Enable "Active" for all release tags
- Set `stable` to track the latest release
- Set `latest` to track the main branch

### 4. Configure Webhooks

ReadTheDocs automatically creates webhooks. Verify under **Admin** → **Integrations**:

**GitHub Webhook:**
- URL: `https://readthedocs.org/api/v2/webhook/image-filter/...`
- Events: Push, Tag push, Pull request
- Status: Active

If webhook is missing, click "Add integration" → "GitHub incoming webhook"

### 5. Environment Variables (Optional)

Go to **Admin** → **Environment Variables** to add secrets:

- `GITHUB_TOKEN`: For accessing private repositories or API rate limits
- Any other build-time secrets

### 6. Notification Settings

Go to **Admin** → **Notifications**:

- ✓ Enable "Send notification on build failure"
- Add email addresses for build notifications
- Configure Slack/webhook integrations if desired

### 7. Build Configuration

The `.readthedocs.yaml` file in the repository root defines:

```yaml
version: 2
build:
  os: ubuntu-22.04
  tools:
    python: "3.10"
  jobs:
    pre_build:
      - doxygen Doxyfile
  apt_packages:
    - doxygen
    - graphviz
    - libopencv-dev
python:
  install:
    - method: pip
      path: docs/sphinx
      extra_requirements:
        - docs
sphinx:
  configuration: docs/sphinx/source/conf.py
```

## Testing the Build

### Trigger Manual Build

1. Go to **Builds** tab
2. Click "Build Version"
3. Select version to build
4. Monitor build progress

### Check Build Logs

If build fails:

1. Go to **Builds** → Click failed build
2. Review build log for errors
3. Common issues:
   - Missing dependencies → Update `.readthedocs.yaml`
   - Doxygen errors → Check `Doxyfile`
   - Sphinx errors → Check `conf.py`

## Accessing Documentation

### URLs

- **Latest (main branch):** https://image-filter.readthedocs.io/en/latest/
- **Stable (release):** https://image-filter.readthedocs.io/en/stable/
- **Specific version:** https://image-filter.readthedocs.io/en/v0.1.0/

### Version Selector

Users can switch versions using the version selector in the bottom-left corner of the documentation.

## GitHub Actions Integration

The GitHub Actions workflow (`.github/workflows/documentation.yml`) complements ReadTheDocs:

**What GitHub Actions Does:**
- Runs validation checks (spell check, link check)
- Checks for undocumented APIs
- Posts PR comments with documentation issues
- Creates PR preview artifacts

**What ReadTheDocs Does:**
- Builds and hosts documentation
- Manages versioning
- Provides search functionality
- Handles SSL and CDN

## Maintenance

### Adding New Versions

When creating a new release:

1. Tag the release: `git tag v0.2.0 && git push origin v0.2.0`
2. ReadTheDocs automatically:
   - Detects the new tag
   - Triggers a build for that version
   - Updates the version selector

### Updating Documentation

On every push to `main`:

1. GitHub Actions runs validation
2. ReadTheDocs webhook is triggered
3. ReadTheDocs rebuilds `latest` documentation
4. Updated docs are automatically deployed

### Monitoring

**Build Status Badge:**

Add to README.md:

```markdown
[![Documentation Status](https://readthedocs.org/projects/image-filter/badge/?version=latest)](https://image-filter.readthedocs.io/en/latest/?badge=latest)
```

**Health Checks:**

- Monitor build success rate under **Admin** → **Builds**
- Set up email notifications for failed builds
- Review analytics under **Admin** → **Traffic Analytics**

## Troubleshooting

### Build Fails: Doxygen Not Found

**Error:** `doxygen: command not found`

**Solution:** Add to `.readthedocs.yaml`:

```yaml
build:
  apt_packages:
    - doxygen
```

### Build Fails: Missing Python Dependencies

**Error:** `ModuleNotFoundError: No module named 'breathe'`

**Solution:** Ensure `pyproject.toml` includes `[project.optional-dependencies]`:

```toml
[project.optional-dependencies]
docs = [
    "sphinx>=7.2.6",
    "breathe>=4.35.0",
    ...
]
```

### Build Timeout

**Error:** Build exceeds 15-minute limit

**Solution:**
- Optimize Doxygen: Exclude unnecessary files
- Reduce documentation size
- Consider ReadTheDocs for Business for longer builds

### Version Not Showing

**Problem:** New release tag doesn't appear in version selector

**Solution:**
1. Go to **Admin** → **Versions**
2. Find the version in "Inactive Versions"
3. Click "Edit"
4. Check "Active" and "Public"
5. Save

## Support

- **ReadTheDocs Documentation:** https://docs.readthedocs.io/
- **Support:** https://readthedocs.org/support/
- **Status:** https://status.readthedocs.com/
