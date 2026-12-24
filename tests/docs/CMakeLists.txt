# SPDX-License-Identifier: MIT
# The examples are compiled without linking. The harness reads the document
# blocks at configure time.
house_cxx_add_doc_examples(posix_http_doc_examples PACKAGE posix_http
    DOCUMENTS ${PROJECT_SOURCE_DIR}/README.md
              ${PROJECT_SOURCE_DIR}/docs/usage-guide.md
    HARNESS_DIR ${CMAKE_CURRENT_SOURCE_DIR}
    LIBRARIES emb_http::core posix_http::core)
