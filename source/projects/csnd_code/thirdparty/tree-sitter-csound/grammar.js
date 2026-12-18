/**
 * Tree-sitter grammar for Csound CSD, orchestra and score text.
 * A token grammar for highlighting: source_file is a flat token sequence.
 * https://csound.com/
 */

module.exports = grammar({
  name: 'csound',

  extras: $ => [
    /[ \t\r]+/,
  ],

  rules: {
    source_file: $ => repeat($._token),

    _token: $ => choice(
      $.xml_tag,
      $.preproc,
      $.macro,
      $.header_var,
      $.instrument_keyword,
      $.opcode_keyword,
      $.block_keyword,
      $.control_keyword,
      $.type_keyword,
      $.comment,
      $.block_comment,
      $.pfield,
      $.variable,
      $.number,
      $.string,
      $.brace_string,
      $.bracket,
      $.operator,
      $.identifier,
      token(prec(-1, /\n/)),
      token(prec(-1, /[^ \t\r\n]/)),  // the rest but spaces, below every token above
    ),

    // CSD section tags: <CsoundSynthesizer>, <CsOptions>, <CsInstruments>, <CsScore>, ...
    xml_tag: $ => /<\/?Cs[A-Za-z]*>/,

    // Preprocessor: #define, #include, #undef, #ifdef, #ifndef, #else, #end, #includestr
    preproc: $ => /#(define|include|includestr|undef|ifdef|ifndef|else|end)/,

    // Macro use: $NAME or $NAME.
    macro: $ => /\$[A-Za-z_][A-Za-z0-9_]*\.?/,

    // Header variables: sr, ksmps, nchnls, 0dbfs, A4
    header_var: $ => choice(
      'sr', 'kr', 'ksmps', 'nchnls', 'nchnls_i', '0dbfs', 'A4',
    ),

    // Instrument/opcode definition keywords
    instrument_keyword: $ => 'instr',
    opcode_keyword: $ => 'opcode',

    // Block end keywords
    block_keyword: $ => choice(
      'endin', 'endop',
      'xin', 'xout',
    ),

    // Control flow keywords
    control_keyword: $ => choice(
      'if', 'then', 'ithen', 'kthen', 'elseif', 'else', 'endif', 'fi',
      'while', 'do', 'od', 'endwhile',
      'until', 'enduntil',
      'goto', 'igoto', 'kgoto', 'tigoto', 'cigoto',
    ),

    // Type keywords
    type_keyword: $ => choice('init', 'struct', 'endstruct'),

    // Variables: ivar, k1, avar, Svar, fsig, wsig, bvar and their g- globals. Opcodes such as
    // `inch` also match; the highlighter checks the opcode list first.
    variable: $ => /g?[ikafwSbB][a-zA-Z0-9_]+/,

    // P-fields: p1, p2, p3, p4, etc.
    pfield: $ => /p[0-9]+/,

    bracket: $ => choice('(', ')', '[', ']', '{', '}'),

    operator: $ => choice(
      '=',
      '+', '-', '*', '/', '%', '^',
      '==', '!=', '<=', '>=', '<', '>',
      '&&', '||', '&', '|', '#', '~', '!',
      ',', ':', '?',
      '+=', '-=', '*=', '/=',
    ),

    // Literals
    number: $ => /-?[0-9]+(\.[0-9]*)?([eE][+-]?[0-9]+)?|-?\.[0-9]+([eE][+-]?[0-9]+)?|0[xX][0-9a-fA-F]+/,

    string: $ => seq(
      '"',
      repeat(choice($.escape_sequence, token.immediate(prec(1, /[^"\\\n]+/)))),
      token.immediate('"'),
    ),
    escape_sequence: $ => token.immediate(/\\./),

    // {{ multi-line string }}
    brace_string: $ => /\{\{([^}]|\}[^}])*\}\}/,

    // Identifiers (opcodes, labels, instrument names, score statements)
    identifier: $ => /[a-zA-Z_][a-zA-Z0-9_]*/,

    // Comments
    comment: $ => token(choice(/;[^\n]*/, /\/\/[^\n]*/)),
    block_comment: $ => seq('/*', /[^*]*\*+([^/*][^*]*\*+)*/, '/'),
  },
});
