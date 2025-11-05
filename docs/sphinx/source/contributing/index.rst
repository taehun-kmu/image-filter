Contributing to image-filter
=============================

Thank you for your interest in contributing to image-filter!

Documentation Contributions
----------------------------

### Adding API Documentation

When adding new public APIs, include complete Doxygen comments:

.. code-block:: cpp

   /**
    * @brief Brief one-line description
    *
    * Detailed description of functionality, behavior, and usage.
    *
    * @param input Description of input parameter
    * @param radius Description of radius parameter (constraints, units)
    * @return Description of return value and possible errors
    *
    * @example
    * @code
    * BoxBlur blur(5);
    * auto result = blur.Apply(image);
    * if (result.IsOk()) {
    *     // Use blurred image
    * }
    * @endcode
    */
   Result<Image> Apply(const Image& input, int radius);

### Documentation Standards

- **Brief**: Single sentence summary (required)
- **Details**: Multi-paragraph explanation (required for complex APIs)
- **Parameters**: Document each parameter with constraints
- **Return**: Explain return value and error conditions
- **Examples**: Include usage examples for non-obvious APIs

### Building Documentation Locally

Build and preview documentation before submitting:

.. code-block:: bash

   # Generate Doxygen XML
   doxygen Doxyfile

   # Build Sphinx documentation
   cd docs/sphinx
   uv sync
   uv run sphinx-build -b html source build/html

   # Open in browser
   open build/html/index.html

### Running Documentation Checks

Validate your documentation changes:

.. code-block:: bash

   cd docs/sphinx

   # Run all validation checks
   ./scripts/validate_docs.sh

   # Check for undocumented APIs
   ./scripts/automate_doxygen.sh check

   # Generate documentation templates
   ./scripts/automate_doxygen.sh generate

Pull Request Process
---------------------

1. **Fork and Branch**

   - Fork the repository
   - Create a feature branch: ``git checkout -b feature/my-feature``

2. **Make Changes**

   - Follow coding standards
   - Add tests for new functionality
   - Update documentation

3. **Pre-commit Checks**

   .. code-block:: bash

      # Install pre-commit hooks
      pre-commit install

      # Run checks
      pre-commit run --all-files

4. **Submit Pull Request**

   - Push to your fork
   - Open PR against ``develop`` branch
   - Fill out PR template completely
   - Link related issues

5. **Address Review Feedback**

   - Respond to review comments
   - Make requested changes
   - Re-request review when ready

Review Process
--------------

Your PR will be reviewed for:

- **Code Quality**: Follows project standards
- **Test Coverage**: Adequate tests included
- **Documentation**: APIs documented, guides updated
- **CI Checks**: All automated checks pass

See :doc:`/docs/DOCUMENTATION_REVIEW_CHECKLIST` for detailed review criteria.

Getting Help
------------

- **GitHub Discussions**: Ask questions, share ideas
- **GitHub Issues**: Report bugs, request features
- **Documentation**: https://image-filter.readthedocs.io/

Code of Conduct
---------------

Please note we have a code of conduct. Follow it in all interactions with the project.
