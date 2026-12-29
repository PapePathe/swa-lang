#include <errors/messages.h>

static const Messages ENGLISH = {
    "error",
    "help",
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
    }};

static const Messages FRENCH = {
    "erreur",
    "aide",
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
