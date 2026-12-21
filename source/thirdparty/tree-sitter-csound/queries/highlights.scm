; Csound syntax highlighting queries (editors only; csnd_code maps node types itself)

(comment) @comment
(block_comment) @comment

(xml_tag) @keyword.directive
(preproc) @keyword.directive
(macro) @constant.macro

(header_var) @variable.builtin

(instrument_keyword) @keyword.function
(opcode_keyword) @keyword.function
(block_keyword) @keyword
(control_keyword) @keyword.control
(type_keyword) @keyword

(variable) @variable
(pfield) @variable.parameter

(number) @number
(string) @string
(brace_string) @string
(escape_sequence) @string.escape

(bracket) @punctuation.bracket
(operator) @operator

(identifier) @function
