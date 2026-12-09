# Generative C++: the paper

LaTeX source of the paper that introduces gcpp: design and rationale, implementation in Clang,
examples, discussion, and proposed standard wording. The language itself is specified in
`recon/spec/behavior.md`; the paper describes only what the specification says.

- `generative-cpp.tex`: main file; `style.tex`: listings and wording macros; `sections/*.tex`: one file per section.
- `generative-cpp.pdf`: the compiled paper.

Build (needs TeX Live with latexmk; no extra packages beyond a standard TeX Live install):

```
sh build.sh                                   # Linux, or inside WSL
wsl -d Ubuntu-24.04 -- sh build.sh            # from Windows, in this directory
```

Intermediate files go to `build/` (not committed).
