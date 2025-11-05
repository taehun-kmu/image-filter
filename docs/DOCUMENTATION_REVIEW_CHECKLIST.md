# Documentation Review Checklist

Use this checklist when reviewing pull requests that include documentation changes.

## Quick Reference

- [ ] Technical accuracy verified
- [ ] All APIs documented
- [ ] Examples work
- [ ] Links functional
- [ ] Spelling/grammar correct
- [ ] Formatting consistent

## Detailed Checklist

### 1. Technical Accuracy

#### API Documentation
- [ ] Function descriptions are accurate
- [ ] Parameter descriptions match actual behavior
- [ ] Return value documentation is correct
- [ ] Exception/error conditions documented
- [ ] Preconditions and postconditions stated

#### Code Examples
- [ ] Examples compile without errors
- [ ] Examples demonstrate intended usage
- [ ] Examples follow project coding standards
- [ ] Examples include error handling where appropriate
- [ ] Examples are complete (not missing includes/setup)

#### Technical Content
- [ ] Technical concepts explained correctly
- [ ] No outdated information
- [ ] Version-specific content clearly marked
- [ ] Cross-references are accurate

### 2. Completeness

#### For New APIs
- [ ] Public classes have brief and detailed descriptions
- [ ] Public methods have Doxygen comments
- [ ] All parameters documented with `@param`
- [ ] Return values documented with `@return`
- [ ] Exceptions documented with `@throws` (if applicable)
- [ ] Usage examples provided for non-trivial APIs
- [ ] Related APIs cross-referenced

#### For Modified APIs
- [ ] Breaking changes clearly documented
- [ ] Migration guide provided (if needed)
- [ ] Deprecation warnings added (if applicable)
- [ ] Version information updated

#### For User Guides
- [ ] Prerequisites listed
- [ ] Step-by-step instructions provided
- [ ] Expected outcomes described
- [ ] Troubleshooting section included
- [ ] Related topics linked

### 3. Quality

#### Writing Quality
- [ ] Clear and concise language
- [ ] Active voice preferred
- [ ] Technical jargon explained
- [ ] Consistent terminology
- [ ] Proper spelling and grammar
- [ ] Appropriate level for target audience

#### Formatting
- [ ] Headings follow hierarchy (H1 → H2 → H3)
- [ ] Code blocks use correct language tags
- [ ] Lists formatted consistently
- [ ] Tables properly structured
- [ ] Images have alt text
- [ ] Links use descriptive text

#### Code Formatting
- [ ] Code examples indented correctly
- [ ] Syntax highlighting applied
- [ ] Comments in code are helpful
- [ ] Code follows project style guide
- [ ] Long lines wrapped appropriately

### 4. Navigation and Structure

#### Links
- [ ] All internal links work
- [ ] External links are valid and relevant
- [ ] Cross-references resolve correctly
- [ ] Anchor links (#sections) work
- [ ] No broken images

#### Organization
- [ ] Content in appropriate section
- [ ] Logical flow of information
- [ ] Table of contents accurate (if present)
- [ ] Related content linked
- [ ] Consistent navigation structure

### 5. Build and Deployment

#### Local Build
- [ ] Sphinx build succeeds without errors
- [ ] Warnings addressed or justified
- [ ] Generated HTML looks correct
- [ ] Navigation works in built docs
- [ ] Search functionality works (if applicable)

#### CI Checks
- [ ] Documentation workflow passes
- [ ] Link check succeeds
- [ ] Spell check passes (or exceptions added)
- [ ] Code examples compile
- [ ] Coverage threshold met

### 6. Accessibility

#### Content Accessibility
- [ ] Headings provide clear structure
- [ ] Images have descriptive alt text
- [ ] Color not sole means of conveying information
- [ ] Tables have proper headers
- [ ] Link text is descriptive

#### Code Accessibility
- [ ] Code examples can be copy-pasted
- [ ] Commands clearly marked
- [ ] Output examples provided where helpful

### 7. Maintenance

#### Sustainability
- [ ] Documentation can be easily updated
- [ ] No hard-coded version numbers (use substitutions)
- [ ] External dependencies documented
- [ ] Build process documented

#### Versioning
- [ ] Version-specific content marked
- [ ] Deprecation notices included
- [ ] Migration guides provided
- [ ] Changelog updated (if applicable)

## Review Types

### Quick Review (Minor Changes)

For typo fixes, formatting tweaks, small clarifications:

- [ ] Changes are correct
- [ ] No new errors introduced
- [ ] Build still succeeds

**Time estimate:** 5-10 minutes

### Standard Review (Normal PRs)

For new documentation pages, API additions, guide updates:

- [ ] Complete Section 1 (Technical Accuracy)
- [ ] Complete Section 2 (Completeness)
- [ ] Complete Section 3 (Quality)
- [ ] Complete Section 5 (Build and Deployment)

**Time estimate:** 20-30 minutes

### Comprehensive Review (Major Changes)

For architectural docs, large refactors, new features:

- [ ] Complete all sections (1-7)
- [ ] Test all examples manually
- [ ] Review against requirements
- [ ] Verify consistency with existing docs

**Time estimate:** 1-2 hours

## Common Issues and How to Address

### Issue: Missing Parameter Documentation

**Problem:** Function has undocumented parameters

**Solution:**
```cpp
// Bad
/**
 * @brief Applies blur filter
 */
Result<Image> Apply(const Image& input, int radius);

// Good
/**
 * @brief Applies box blur filter to image
 *
 * @param input Source image to blur
 * @param radius Blur radius in pixels (must be > 0)
 * @return Blurred image or error
 */
Result<Image> Apply(const Image& input, int radius);
```

### Issue: Broken Example

**Problem:** Code example doesn't compile

**Solution:**
- Add missing includes
- Complete partial code
- Use realistic variable names
- Test compilation locally

### Issue: Outdated Information

**Problem:** Documentation describes old API

**Solution:**
- Update to current API
- Add "Changed in version X" note
- Provide migration guide
- Keep old version docs available

## Reviewer Notes Template

When requesting changes, use this template:

```markdown
## Documentation Review

### Technical Issues
- [ ] Issue 1: Description and location
- [ ] Issue 2: Description and location

### Suggestions
- Suggestion 1
- Suggestion 2

### Questions
- Question 1
- Question 2

### Approval Conditions
Before approval, please address:
1. Fix technical issue 1
2. Clarify question 1
```

## After Review

### Approval Criteria

Documentation PR can be approved when:

- [ ] All technical issues resolved
- [ ] Questions answered satisfactorily
- [ ] CI checks pass
- [ ] Examples verified
- [ ] No unresolved conversations

### Post-Merge Verification

After merge, verify:

- [ ] ReadTheDocs build succeeds
- [ ] Documentation appears correctly on site
- [ ] Search finds new content
- [ ] Links work in deployed version

## Resources

- [Documentation Style Guide](../standards/documentation/style-guide.md) (if exists)
- [API Documentation Standards](../standards/cpp/doxygen_style.md) (if exists)
- [Sphinx Documentation](https://www.sphinx-doc.org/)
- [Doxygen Manual](https://www.doxygen.nl/manual/)
