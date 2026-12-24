cmake_minimum_required(VERSION 3.20)
project(maby_doc NONE)

set(MABY_DOC_PDFS maby mp1 mp2 mp)

set(Python3_FIND_STRATEGY VERSION)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(MABY_DOC_MAKE make)
find_program(MABY_DOC_XELATEX xelatex)
find_program(MABY_DOC_LATEXMK latexmk)
find_program(MABY_DOC_INKSCAPE inkscape)

set(venv ${CMAKE_BINARY_DIR}/.venv)
set(source ${CMAKE_SOURCE_DIR}/source)
set(latex ${CMAKE_BINARY_DIR}/latex)
set(pdf ${CMAKE_BINARY_DIR}/pdf)

add_custom_command(OUTPUT ${venv}/installed
    COMMAND ${Python3_EXECUTABLE} -m venv ${venv}
    COMMAND ${venv}/bin/pip install --quiet -r ${CMAKE_SOURCE_DIR}/requirements.txt
    COMMAND ${CMAKE_COMMAND} -E touch ${venv}/installed
    DEPENDS ${CMAKE_SOURCE_DIR}/requirements.txt
    COMMENT "Installing Sphinx"
    VERBATIM
)
add_custom_target(doc_venv DEPENDS ${venv}/installed)

add_custom_target(doc_html
    COMMAND ${venv}/bin/sphinx-build -q -b html -d ${CMAKE_BINARY_DIR}/doctrees/html ${source} ${CMAKE_BINARY_DIR}/html
    COMMAND ${CMAKE_COMMAND} -E echo "HTML: ${CMAKE_BINARY_DIR}/html/index.html"
    VERBATIM
)
add_dependencies(doc_html doc_venv)

add_custom_target(doc DEPENDS doc_html)

if(MABY_DOC_MAKE AND MABY_DOC_XELATEX AND MABY_DOC_LATEXMK AND MABY_DOC_INKSCAPE)
    add_custom_target(doc_latex
        COMMAND ${venv}/bin/sphinx-build -q -b latex -d ${CMAKE_BINARY_DIR}/doctrees/latex ${source} ${latex}
        VERBATIM
    )
    add_dependencies(doc_latex doc_venv)

    foreach(name ${MABY_DOC_PDFS})
        add_custom_target(doc_${name}
            COMMAND ${MABY_DOC_MAKE} -C ${latex} "LATEXMKOPTS=-silent -interaction=nonstopmode" ${name}.pdf
            COMMAND ${CMAKE_COMMAND} -E make_directory ${pdf}
            COMMAND ${CMAKE_COMMAND} -E copy ${latex}/${name}.pdf ${pdf}/${name}.pdf
            COMMAND ${CMAKE_COMMAND} -E echo "PDF: ${pdf}/${name}.pdf"
            VERBATIM
        )
        add_dependencies(doc_${name} doc_latex)
        add_dependencies(doc doc_${name})
    endforeach()
else()
    message(STATUS "Only doc_html is available, the PDFs need make, xelatex, latexmk and inkscape")
endif()
