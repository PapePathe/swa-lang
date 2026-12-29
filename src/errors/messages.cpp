#include <errors/messages.h>
#include <lexer/tokentypestring.h>

static const Messages ENGLISH = {
    "error",
    "help",
    {
        {TokenType::IDENTIFIER, "a name"},
        {TokenType::STRING_LITERAL, "a string"},
        {TokenType::ASSIGNMENT, "':='"},
        {TokenType::COLON, "':'"},
        {TokenType::SEMICOLON, "';'"},
        {TokenType::COMMA, "','"},
        {TokenType::OPEN_PAREN, "'('"},
        {TokenType::CLOSE_PAREN, "')'"},
        {TokenType::OPEN_CURLY, "'{'"},
        {TokenType::CLOSE_CURLY, "'}'"},
        {TokenType::OPEN_BRACKET, "'['"},
        {TokenType::CLOSE_BRACKET, "']'"},
    },
    {
        {ErrorId::MissingDialectLine,
         {"missing dialect line", "",
          "start the file with a line such as dialect:english;"}},
        {ErrorId::UnknownDialect, {"unknown dialect '{dialect}'", "", ""}},
        {ErrorId::WrongDialectKeyword,
         {"wrong keyword for the {dialect} dialect", "",
          "write {keyword}:{dialect};"}},
        {ErrorId::StartInModule,
         {"a module cannot define start",
          "only the program's own file has start", ""}},
        {ErrorId::UnknownModule,
         {"unknown module '{module}'",
          "no {file} next to this file or in the standard library", ""}},
        {ErrorId::UnexpectedEndOfFile,
         {"Unexpected end of file. Expected: {expected}", "", ""}},
        {ErrorId::UnexpectedToken, {"Unexpected token: ```{token}```", "", ""}},
        {ErrorId::UnexpectedType, {"Unexpected type: ```{token}```", "", ""}},
        {ErrorId::ExpectedExpression,
         {"Expected expression but got {token}", "", ""}},
        {ErrorId::UnclosedCall,
         {"unclosed function call parameter block",
          "expected a closing ')' to match the open parenthesis",
          "add a closing parenthesis to terminate the call parameters list"}},
        {ErrorId::UnclosedIndex,
         {"Missing closing bracket in array subscript access site",
          "Expected a matching ']' to finish indexing calculations",
          "Add a closing bracket ']'"}},
        {ErrorId::UnclosedArrayType,
         {"expected close bracket in array or slice", "", ""}},
        {ErrorId::ArrayElementsNotSeparated,
         {"Expected comma or ']' in array initializer", "", ""}},
        {ErrorId::JumpWithoutSemicolon,
         {"'{keyword}' must be terminated by a semi colon", "",
          "add ; after '{keyword}'"}},
        {ErrorId::StatementWithoutSemicolon,
         {"{keyword} statement must be terminated by a semi colon", "",
          "add ; after the {keyword} statement"}},
        {ErrorId::FormattedPrintWithoutSemicolon,
         {"formatted print statement must be terminated by a semi colon", "",
          "add ; after the {keyword} statement"}},
        {ErrorId::AssignmentWithoutSemicolon,
         {"expected assignment to end with a semicolon", "", ""}},
        {ErrorId::DeclarationWithoutSemicolon,
         {"expected variable declaration to end with a semicolon", "", ""}},
        {ErrorId::EmptyPrint,
         {"print expr should have at least one value", "", ""}},
        {ErrorId::EmptyFormattedPrint,
         {"formatted print expr should have at least one value", "", ""}},
        {ErrorId::PrintFormatNotAString,
         {"First arg to formatted print expr should be a string", "", ""}},
        {ErrorId::SingleReturnType,
         {"Expected several return types", "",
          "write one return type without parentheses"}},
    }};

static const Messages FRENCH = {
    "erreur",
    "aide",
    {
        {TokenType::IDENTIFIER, "un nom"},
        {TokenType::STRING_LITERAL, "une chaîne"},
    },
    {
        {ErrorId::MissingDialectLine,
         {"la ligne du dialecte est absente", "",
          "commencez le fichier par une ligne comme dialecte:french;"}},
        {ErrorId::UnknownDialect, {"dialecte inconnu '{dialect}'", "", ""}},
        {ErrorId::WrongDialectKeyword,
         {"mauvais mot-clé pour le dialecte {dialect}", "",
          "écrivez {keyword}:{dialect};"}},
        {ErrorId::StartInModule,
         {"un module ne peut pas définir demarrer",
          "seul le fichier du programme contient demarrer", ""}},
        {ErrorId::UnknownModule,
         {"module inconnu '{module}'",
          "{file} n'est ni à côté de ce fichier ni dans la bibliothèque "
          "standard",
          ""}},
        {ErrorId::UnexpectedEndOfFile,
         {"fin de fichier inattendue, il manque {expected}", "", ""}},
        {ErrorId::UnexpectedToken,
         {"élément inattendu : ```{token}```", "", ""}},
        {ErrorId::UnexpectedType, {"type inattendu : ```{token}```", "", ""}},
        {ErrorId::ExpectedExpression,
         {"une expression est attendue, mais on trouve {token}", "", ""}},
        {ErrorId::UnclosedCall,
         {"l'appel de fonction n'est pas fermé",
          "il manque une ')' pour fermer la parenthèse ouverte",
          "ajoutez une parenthèse fermante après les arguments"}},
        {ErrorId::UnclosedIndex,
         {"l'accès au tableau n'est pas fermé",
          "il manque un ']' après l'indice", "ajoutez un crochet fermant ']'"}},
        {ErrorId::UnclosedArrayType,
         {"il manque un crochet fermant dans le type du tableau", "", ""}},
        {ErrorId::ArrayElementsNotSeparated,
         {"il manque une virgule ou un ']' dans le tableau", "", ""}},
        {ErrorId::JumpWithoutSemicolon,
         {"'{keyword}' doit se terminer par un point-virgule", "",
          "ajoutez ; après '{keyword}'"}},
        {ErrorId::StatementWithoutSemicolon,
         {"l'instruction {keyword} doit se terminer par un point-virgule", "",
          "ajoutez ; après l'instruction {keyword}"}},
        {ErrorId::FormattedPrintWithoutSemicolon,
         {"l'affichage formaté doit se terminer par un point-virgule", "",
          "ajoutez ; après l'instruction {keyword}"}},
        {ErrorId::AssignmentWithoutSemicolon,
         {"l'affectation doit se terminer par un point-virgule", "", ""}},
        {ErrorId::DeclarationWithoutSemicolon,
         {"la déclaration de variable doit se terminer par un point-virgule",
          "", ""}},
        {ErrorId::EmptyPrint,
         {"il faut au moins une valeur à afficher", "", ""}},
        {ErrorId::EmptyFormattedPrint,
         {"il faut au moins une valeur pour l'affichage formaté", "", ""}},
        {ErrorId::PrintFormatNotAString,
         {"l'affichage formaté doit commencer par une chaîne", "", ""}},
        {ErrorId::SingleReturnType,
         {"il faut plusieurs types de retour", "",
          "écrivez un seul type de retour sans parenthèses"}},
    }};

const std::unordered_map<std::string, Messages> MESSAGES = {
    {"english", ENGLISH}, {"french", FRENCH}};

const Messages &messagesFor(const std::string &dialect) {
  auto found = MESSAGES.find(dialect);
  return found == MESSAGES.end() ? ENGLISH : found->second;
}

const Message &messageFor(ErrorId id, const std::string &dialect) {
  const auto &errors = messagesFor(dialect).errors;
  auto found = errors.find(id);
  return found == errors.end() ? ENGLISH.errors.at(id) : found->second;
}

std::string tokenName(TokenType type, const std::string &dialect) {
  for (const Messages *messages : {&messagesFor(dialect), &ENGLISH}) {
    auto found = messages->tokens.find(type);
    if (found != messages->tokens.end()) {
      return found->second;
    }
  }
  return tokenTypeToString(type);
}
