#!/usr/bin/env python3
"""Convert token iteration sourceText.find pattern to sourceManager->getSourceText pattern."""

import re
import sys
import os

def convert_file(filepath):
    with open(filepath, 'r') as f:
        content = f.read()

    original = content

    # Skip if already uses sourceManager->getSourceText and no token iteration
    if 'tokens_begin' not in content:
        return False

    # Pattern 1: InstanceSymbol with body.getDefinition
    # void handle(const slang::ast::InstanceSymbol& symbol) {
    #     ...
    #     auto* syntaxNode = symbol.body.getDefinition().getSyntax();
    #     if (!syntaxNode) ...
    #     std::string sourceText;
    #     for (auto it = syntaxNode->tokens_begin(); ... ) {
    #         sourceText += it->rawText();
    #         for (auto& t : it->trivia())
    #             sourceText += t.getRawText();
    #     }

    # Pattern 2: InstanceBodySymbol with getDefinition
    # void handle(const slang::ast::InstanceBodySymbol& symbol) {
    #     ...
    #     auto* syntaxNode = symbol.getDefinition().getSyntax();
    #     ...same token iteration...

    # Replace the token iteration block with sourceManager pattern
    # Match the entire block from syntaxNode declaration to end of for loop

    # First, handle InstanceSymbol -> InstanceBodySymbol conversion
    if 'InstanceSymbol& symbol' in content and 'InstanceBodySymbol' not in content:
        content = content.replace(
            'InstanceSymbol& symbol',
            'InstanceBodySymbol& symbol'
        )
        content = content.replace(
            'symbol.body.getDefinition().getSyntax()',
            'symbol.getDefinition().getSyntax()'
        )

    # Now replace the token iteration block
    # Pattern: syntaxNode declaration + null check + sourceText declaration + for loop
    
    # Multi-line null check pattern
    pattern1 = re.compile(
        r'        auto\* syntaxNode = symbol\.(?:body\.)?getDefinition\(\)\.getSyntax\(\);\n'
        r'        if \(!syntaxNode\)\n'
        r'            return;\n'
        r'        std::string sourceText;\n'
        r'        for \(auto it = syntaxNode->tokens_begin\(\); it != syntaxNode->tokens_end\(\); \+\+it\) \{\n'
        r'            sourceText \+= it->rawText\(\);\n'
        r'            for \(auto& t : it->trivia\(\)\)\n'
        r'                sourceText \+= t\.getRawText\(\);\n'
        r'        \}\n',
        re.MULTILINE
    )
    
    # Single-line null check pattern
    pattern2 = re.compile(
        r'        auto\* syntaxNode = symbol\.(?:body\.)?getDefinition\(\)\.getSyntax\(\);\n'
        r'        if \(!syntaxNode\) return;\n'
        r'        std::string sourceText;\n'
        r'        for \(auto it = syntaxNode->tokens_begin\(\); it != syntaxNode->tokens_end\(\); \+\+it\) \{\n'
        r'            sourceText \+= it->rawText\(\);\n'
        r'            for \(auto& t : it->trivia\(\)\)\n'
        r'                sourceText \+= t\.getRawText\(\);\n'
        r'        \}\n',
        re.MULTILINE
    )

    # Block with braces around null check
    pattern3 = re.compile(
        r'        auto\* syntaxNode = symbol\.(?:body\.)?getDefinition\(\)\.getSyntax\(\);\n'
        r'        if \(!syntaxNode\) \{\n'
        r'            return;\n'
        r'        \}\n'
        r'        std::string sourceText;\n'
        r'        for \(auto it = syntaxNode->tokens_begin\(\); it != syntaxNode->tokens_end\(\); \+\+it\) \{\n'
        r'            sourceText \+= it->rawText\(\);\n'
        r'            for \(auto& t : it->trivia\(\)\)\n'
        r'                sourceText \+= t\.getRawText\(\);\n'
        r'        \}\n',
        re.MULTILINE
    )

    replacement = (
        '        auto bufID = symbol.location.buffer();\n'
        '        auto sourceText = std::string(sourceManager->getSourceText(bufID));\n'
        '        if (sourceText.empty()) return;\n'
    )

    for pat in [pattern1, pattern2, pattern3]:
        if pat.search(content):
            content = pat.sub(replacement, content)
            break
    else:
        # Try a more flexible pattern - the indentation might vary
        pattern_flex = re.compile(
            r'(\s*)auto\* syntaxNode = symbol\.(?:body\.)?getDefinition\(\)\.getSyntax\(\);\n'
            r'\s*if \(!syntaxNode\)[^;]*?return;\n'
            r'\s*std::string sourceText;\n'
            r'\s*for \(auto it = syntaxNode->tokens_begin\(\);[^\n]*\n'
            r'(?:\s*sourceText \+= it->rawText\(\);\n)?'
            r'(?:\s*for \(auto& t : it->trivia\(\)\)\n)?'
            r'(?:\s*sourceText \+= t\.getRawText\(\);\n)?'
            r'\s*\}\n',
            re.MULTILINE
        )
        m = pattern_flex.search(content)
        if m:
            indent = m.group(1)
            repl = (
                f'{indent}auto bufID = symbol.location.buffer();\n'
                f'{indent}auto sourceText = std::string(sourceManager->getSourceText(bufID));\n'
                f'{indent}if (sourceText.empty()) return;\n'
            )
            content = pattern_flex.sub(repl, content)

    # Also fix string_view::npos to string::npos where sourceText is now std::string
    content = content.replace('std::string_view::npos', 'std::string::npos')

    if content != original:
        with open(filepath, 'w') as f:
            f.write(content)
        return True
    return False

def main():
    tidy_dir = os.path.dirname(os.path.abspath(__file__))
    rules_file = os.path.join(tidy_dir, 'sourcetext_rules.txt')
    
    with open(rules_file) as f:
        rules = [line.strip() for line in f if line.strip()]

    converted = 0
    failed = []
    for rule_path in rules:
        full_path = os.path.join(tidy_dir, rule_path)
        if not os.path.exists(full_path):
            continue
        if 'tokens_begin' not in open(full_path).read():
            continue
        if convert_file(full_path):
            converted += 1
            print(f"  CONVERTED: {os.path.basename(full_path)}")
        else:
            # Check if tokens_begin is still there
            if 'tokens_begin' in open(full_path).read():
                failed.append(os.path.basename(full_path))
                print(f"  FAILED: {os.path.basename(full_path)}")

    print(f"\nConverted: {converted}")
    print(f"Failed: {len(failed)}")
    if failed:
        print("Failed files:")
        for f in failed:
            print(f"  {f}")

if __name__ == '__main__':
    main()
