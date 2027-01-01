// mod-tofu-exchange: script loader.
// The core calls Add<folder name with '-' replaced by '_'>Scripts() for each folder in modules/.

void AddSC_tofu_exchange();
void AddSC_tofu_exchange_membership();
void AddSC_tofu_exchange_loan();
void AddSC_tofu_exchange_assurance();
void AddSC_tofu_exchange_notes();
void AddSC_tofu_exchange_wealth();
void AddSC_tofu_exchange_brutosaur();
void AddSC_tofu_exchange_gilded();
void AddSC_tofu_exchange_tokens();

void Addmod_tofu_exchangeScripts()
{
    AddSC_tofu_exchange();
    AddSC_tofu_exchange_membership();
    AddSC_tofu_exchange_loan();
    AddSC_tofu_exchange_assurance();
    AddSC_tofu_exchange_notes();
    AddSC_tofu_exchange_wealth();
    AddSC_tofu_exchange_brutosaur();
    AddSC_tofu_exchange_gilded();
    AddSC_tofu_exchange_tokens();
}
