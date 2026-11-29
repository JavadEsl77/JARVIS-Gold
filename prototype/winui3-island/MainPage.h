#pragma once

#include "MainPage.g.h"

namespace winrt::JarvisIslandPrototype::implementation
{
    struct MainPage : MainPageT<MainPage>
    {
        MainPage();
        void OnRefreshClicked(IInspectable const&,
                              Microsoft::UI::Xaml::RoutedEventArgs const&);
    };
}
