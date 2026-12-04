#include "../../shared/CatCompanion.hpp"
#include <cassert>

int main() {
    using namespace maowo;
    const std::string cartoon = "builtin:maowo-cartoon";
    const std::string realistic = "builtin:maowo-realistic";
    const std::vector<std::string> available{cartoon, realistic, "abcd"};
    auto selected = toggleListed(cartoon, realistic);
    assert(nextRotation(available, selected, cartoon) == realistic);
    assert(nextRotation(available, selected, realistic) == cartoon);
    assert(nextRotation(available, selected, "missing") == cartoon);
    assert(nextRotation(available, toggleListed(selected, cartoon), realistic) == realistic);
    assert(toggleListed(cartoon, cartoon).empty());
    assert(renameListed("abcd," + selected, "abcd", "ef01") == selected + ",ef01");
    assert(normalizedRotationInterval(60) == 60 && normalizedRotationInterval(3) == 30);

    FocusSession focus;
    assert(!focus.active());
    focus.start(100, 25);
    assert(focus.active() && focus.remaining(101) == 1499 && !focus.shouldFinish(1599));
    assert(focus.shouldFinish(1600));
    focus.stop();
    assert(!focus.shouldFinish(1601));

    const auto random = [] { return 0.99f; };
    Companion realisticCat;
    realisticCat.pointerNearFace = true;
    realisticCat.step(0.04f, Style::Realistic, true, false, 0, random);
    assert(!realisticCat.moving());
    realisticCat.step(0.04f, Style::Realistic, true, true, 0, random);
    assert(realisticCat.moving() && realisticCat.pose.headOffset > 0);
    realisticCat.step(0.04f, Style::Realistic, false, false, 0, random);
    assert(!realisticCat.moving());

    Companion cartoonCat;
    for (int i = 0; i < 170; ++i) cartoonCat.step(0.04f, Style::Cartoon, true, true, 0, random);
    assert(cartoonCat.pose.pawLift > 0.8f);

    Companion originalCat;
    originalCat.requestStretch();
    originalCat.step(0.04f, Style::Original, false, false, 0, random);
    assert(originalCat.pose.stretch == 0);
    originalCat.step(0.04f, Style::Original, true, false, 0, random);
    assert(originalCat.pose.stretch > 0);
    for (int i = 0; i < 50; ++i) originalCat.step(0.04f, Style::Original, true, false, 0, random);
    assert(!originalCat.moving() && originalCat.pose.stretch == 0);
}
