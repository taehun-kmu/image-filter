#!/bin/bash
# Post documentation issues as GitHub PR comment
#
# This script posts a comment on a pull request with a list of
# undocumented API members that need attention.

set -e

# Color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Check required environment variables
if [ -z "$GITHUB_TOKEN" ]; then
    echo -e "${RED}Error: GITHUB_TOKEN environment variable not set${NC}"
    echo "Set it with: export GITHUB_TOKEN=your_token"
    exit 1
fi

if [ -z "$GITHUB_REPOSITORY" ]; then
    echo -e "${RED}Error: GITHUB_REPOSITORY environment variable not set${NC}"
    echo "Example: GITHUB_REPOSITORY=owner/repo"
    exit 1
fi

if [ -z "$PR_NUMBER" ]; then
    echo -e "${RED}Error: PR_NUMBER environment variable not set${NC}"
    echo "Example: PR_NUMBER=123"
    exit 1
fi

# Default values
REPORT_FILE="${1:-undocumented.md}"

# Check if report file exists
if [ ! -f "$REPORT_FILE" ]; then
    echo -e "${RED}Error: Report file not found: $REPORT_FILE${NC}"
    exit 1
fi

echo "========================================"
echo "GitHub PR Comment Poster"
echo "========================================"
echo "Repository: $GITHUB_REPOSITORY"
echo "PR Number:  $PR_NUMBER"
echo "Report:     $REPORT_FILE"
echo ""

# Read report content
REPORT_CONTENT=$(cat "$REPORT_FILE")

# Count undocumented items
UNDOC_COUNT=$(echo "$REPORT_CONTENT" | grep -c "^|" | tail -1 || echo "0")
UNDOC_COUNT=$((UNDOC_COUNT - 2))  # Subtract header rows

# Create comment body
COMMENT_BODY=$(cat <<EOF
## 📚 Documentation Check

$REPORT_CONTENT

---

<details>
<summary>How to fix these issues</summary>

### Adding Doxygen Comments

For each undocumented member, add a Doxygen comment block:

\`\`\`cpp
/**
 * @brief Brief one-line description
 *
 * Detailed description of what this function/class does.
 *
 * @param param_name Description of parameter
 * @return Description of return value
 */
\`\`\`

### Auto-generating Templates

You can generate documentation templates automatically:

\`\`\`bash
cd docs/sphinx
./scripts/generate_doc_templates.py include/your_file.hpp
\`\`\`

### Documentation Standards

- **Brief**: One sentence summary (required)
- **Detailed**: Multi-paragraph explanation (required for complex APIs)
- **Parameters**: Document each parameter's purpose and constraints
- **Return**: Explain return value meaning and possible error conditions
- **Examples**: Include usage examples for non-obvious APIs

</details>

**Please add documentation before merging this PR.**
EOF
)

# Post comment using GitHub API
RESPONSE=$(curl -s -w "\n%{http_code}" \
    -X POST \
    -H "Authorization: token $GITHUB_TOKEN" \
    -H "Accept: application/vnd.github.v3+json" \
    "https://api.github.com/repos/$GITHUB_REPOSITORY/issues/$PR_NUMBER/comments" \
    -d "$(jq -n --arg body "$COMMENT_BODY" '{body: $body}')")

# Extract HTTP status code
HTTP_CODE=$(echo "$RESPONSE" | tail -n1)
RESPONSE_BODY=$(echo "$RESPONSE" | sed '$d')

if [ "$HTTP_CODE" -eq 201 ]; then
    echo -e "${GREEN}✓ Comment posted successfully${NC}"
    echo ""
    echo "View at: https://github.com/$GITHUB_REPOSITORY/pull/$PR_NUMBER"
    exit 0
else
    echo -e "${RED}✗ Failed to post comment${NC}"
    echo "HTTP Status: $HTTP_CODE"
    echo "Response: $RESPONSE_BODY"
    exit 1
fi
