# Branch Protection Configuration

This document describes the recommended branch protection rules for the image-filter repository.

## Protected Branches

Apply these rules to:
- `main`
- `develop`
- `releases/**`

## Configuration Steps

### 1. Navigate to Branch Protection Settings

1. Go to repository Settings
2. Click "Branches" in the left sidebar
3. Click "Add rule" or edit existing rule

### 2. Branch Name Pattern

For main branch:
```
main
```

For release branches:
```
releases/**
```

### 3. Protection Rules

#### Require Pull Request Reviews

- ✓ **Require a pull request before merging**
  - Required approving reviews: **1**
  - ✓ Dismiss stale pull request approvals when new commits are pushed
  - ✓ Require review from Code Owners (if CODEOWNERS file exists)
  - ✗ Require approval of the most recent reviewable push

#### Require Status Checks

- ✓ **Require status checks to pass before merging**
  - ✓ Require branches to be up to date before merging

  **Required checks:**
  - `build-docs` (from documentation.yml)
  - `validate-docs` (from documentation.yml)
  - `check-undocumented` (from documentation.yml, PR only)
  - Any other CI checks from your workflow

#### Additional Settings

- ✓ **Require conversation resolution before merging**
  - All PR comments must be resolved

- ✓ **Require signed commits** (optional, recommended)
  - Ensures commit authenticity

- ✓ **Require linear history** (optional)
  - Prevents merge commits, enforces rebase

- ✓ **Include administrators**
  - Apply rules to repository admins

- ✗ **Allow force pushes**
  - Prevents rewriting history

- ✗ **Allow deletions**
  - Prevents branch deletion

## Documentation-Specific Requirements

### For Documentation Changes

When a PR includes documentation changes (detected by modified files in `docs/` or `include/`):

**Required Checks:**
1. ✓ Documentation builds successfully
2. ✓ No broken links
3. ✓ Spell check passes
4. ✓ Code examples compile (if applicable)
5. ✓ Doxygen coverage meets threshold
6. ✓ All public APIs are documented

**Review Requirements:**
- Technical accuracy review
- Documentation completeness check
- Example validation
- Language/grammar review

### For API Changes

When a PR modifies public APIs (`include/**/*.hpp`):

**Additional Requirements:**
1. ✓ All new APIs have Doxygen comments
2. ✓ Parameter documentation is complete
3. ✓ Return value is documented
4. ✓ Usage examples provided for complex APIs
5. ✓ API changes reflected in user guide

## CODEOWNERS File

Create `.github/CODEOWNERS` to assign reviewers:

```
# Global owners
* @maintainer-username

# Documentation
/docs/ @docs-team @maintainer-username
*.md @docs-team

# Public API headers (require docs review)
/include/ @api-owners @docs-team

# Build configuration
/.github/workflows/ @ci-maintainers
/.readthedocs.yaml @docs-team
/docs/sphinx/ @docs-team
```

## Enforcement

### Pre-merge Checklist

Before merging any PR:

- [ ] All CI checks passed
- [ ] Required reviews obtained
- [ ] All conversations resolved
- [ ] Documentation updated (if applicable)
- [ ] No merge conflicts
- [ ] Branch is up to date with base

### Violation Handling

If protection rules are bypassed:

1. **Immediate Action:**
   - Revert the offending commit
   - Document the incident
   - Notify team leads

2. **Investigation:**
   - Review who bypassed protections
   - Determine if bypass was justified
   - Update procedures if needed

3. **Prevention:**
   - Review admin permissions
   - Update branch protection rules
   - Provide team training

## Automation

### GitHub Actions Integration

The documentation workflow automatically:

1. **On PR Creation:**
   - Builds documentation
   - Runs validation checks
   - Posts review comments with issues
   - Creates preview artifacts

2. **On PR Update:**
   - Re-runs all checks
   - Updates PR comments
   - Regenerates previews

3. **On Merge:**
   - Triggers ReadTheDocs rebuild
   - Updates deployed documentation

### Pre-commit Hooks

Local pre-commit hooks help prevent issues:

```bash
# Install hooks
pre-commit install

# Run manually
pre-commit run --all-files
```

Hooks check:
- Documentation warnings
- Spell checking
- File formatting

## Exceptions

### Emergency Bypasses

In rare emergencies (security patches, critical bugs):

1. Document reason for bypass
2. Notify team immediately
3. Create follow-up issue for proper review
4. Apply fixes in subsequent PR

### Temporary Rule Relaxation

For special situations (major refactoring, release preparation):

1. Get approval from 2+ maintainers
2. Document in GitHub issue
3. Set time limit for relaxation
4. Restore rules immediately after

## Monitoring

### Regular Review

Review protection effectiveness:

- **Weekly:** Check bypass incidents
- **Monthly:** Review required checks
- **Quarterly:** Audit CODEOWNERS accuracy
- **Yearly:** Full protection rules review

### Metrics to Track

- PR merge time (documentation changes)
- Number of documentation-related reverts
- Pre-merge documentation issues caught
- Post-merge documentation bugs

## Resources

- [GitHub Branch Protection Documentation](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches)
- [About CODEOWNERS](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-code-owners)
